#include "../inc/webserv.hpp"// RAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAh (???)

void	webserv::check_default()
{
	map<string, ConfigC> ugly = c.get<map<string, ConfigC> >();
	map<string, ConfigC> d = ugly.at("default").get<map<string, ConfigC> >();
	d.at("PageIsDirectory").get<string>();
	d.at("PageNotFound").get<string>();
	d.at("Redirect").get<string>();
	d.at("Database").get<string>();
	d.at("Home").get<string>();
	d.at("Page").get<string>();
	d.at("Listing").get<double>();
	d.at("Upload").get<double>();
	d.at("ClientMaxBodySize").get<double>();
	vector<ConfigC> m = d.at("Method").get<vector<ConfigC> >();
	vector<string> met;
	met.push_back("GET");
	met.push_back("POST");
	met.push_back("DELETE");
	for (vector<string>::iterator it = met.begin(); it != met.end(); it++)
	{
		size_t i;
		for (i = 0; i < m.size(); i++)
		{
			if (m[i].get<string>() == *it)
				break ;
		}
		if (i == m.size())
			throw ExInvalidConfig();
	}
}

//"0.0.0.0", 54000 => default values to put in config
//Ipa is useless, port is used and should be reusable, need to save every res and all their binded s
webserv::webserv(ConfigC config) : c(config)
{
	webconfig html;
	html.up_path("Data/sys/html_codes.json");
	int e = 0;
	codes = html.parse(&e);
	check_default();
	vector<ConfigC> cp = c.getMap().at("port").get<vector<ConfigC> >();
	for (vector<ConfigC>::iterator it = cp.begin(); it != cp.end(); it++)
	{
		if (!init((*it).get<string>()))
			cout << (*it).getStr() << " initialised successfully" << endl;
	} //missing default/special config
	if (pl.empty())
		throw ExInvalidConfig();
}

int	webserv::init(string p)//implement multiple ports pls
{
	if (p.empty())
		return (cerr << "invalid port" << endl, 1);
	//s = socket(AF_INET, SOCK_STREAM | SOCK_NONBLOCK, 0); //linux only
	int s = socket(AF_INET, SOCK_STREAM, 0);
	if (s < 0)
		return (cerr << "socket() failed in init" << endl, 1);
	int on = 1; //on or off
	if (0 > setsockopt(s, SOL_SOCKET,  SO_REUSEADDR, (char *)&on, sizeof(on)))
		return (close(s), cerr << "reusable sockets failed in init" << endl, 1);

	hints.ai_flags		= AI_PASSIVE;
	hints.ai_protocol	= 0;
	hints.ai_addrlen	= 0;
	hints.ai_addr		= NULL;
	hints.ai_canonname	= NULL;
	hints.ai_next		= NULL;
	hints.ai_family		= AF_INET; //check if settings are correct
	hints.ai_socktype = SOCK_STREAM;

	//res[p] gets created on the spot
	res[p] = NULL;
	if (0 > getaddrinfo(NULL, p.c_str(), &hints, &(res[p]))) //dont forget to freeaddr//NULL can be replaced by "localhost"
		return (close(s), cerr << "getaddrinfo() failed in init" << endl, 1);
	if (0 > bind(s, res[p]->ai_addr, res[p]->ai_addrlen))
		return (close(s), freeaddrinfo(res[p]), cerr << "bind() failed in init" << endl, 1);
	if (0 > listen(s, SOMAXCONN))
		return (close(s), freeaddrinfo(res[p]), cerr << "listen() failed in init" << endl, 1);
	fcntl(s, F_SETFL, fcntl(s, F_GETFL) | O_NONBLOCK); //for mac

	sl.push_back(s);
	pl.push_back(p);
	pollfd add;
	add.fd = s;
	add.events = POLLIN;
	add.revents = 0;
	m.push_back(add); //push_back the full pollfd struct
	return (0);
}

webserv::~webserv()
{
	for (size_t k = 0; k < m.size(); k++)
	{
		if (m[k].fd > 0)
			close(m[k].fd); // >:D 
	}
	for (map<string, addrinfo *>::iterator it = res.begin(); it != res.end(); it++)
	{
		if (it->second)
			freeaddrinfo(it->second);
	}
}

int	webserv::onConnect(int& s) //adds new socket to master[]
{
	int ns = 1;
	while (ns >= 0) //handles every connection in one go
	{
		ns = accept(s, NULL, NULL);
		if (ns < 0)
		{
			if (errno != EWOULDBLOCK)
				cout << "Invalid connection: " << errno << endl;
			break ;
		}
		// fcntl(ns, F_SETFL, fcntl(ns, F_GETFL) | O_NONBLOCK); //makes socket non blocking
		pollfd add;
		add.fd = ns;
		add.events = POLLIN;
		add.revents = 0;
		m.push_back(add);
		// cout << "new connection added successfully -> " << ns << "-" << m.size() << endl;
	}
	return (0);
}

int	webserv::onDisconnect() //remove socket from master[]
{
	// cout << "Disconnect" << endl; //ERROR NOT TRIGGERED
	close(m[isock].fd);
	vector<pollfd> n;
	for (int k = 0; k < (int)m.size(); k++)
	{
		if (isock != k)
			n.push_back(m[k]);
	}
	isock--;
	m = n;
	return (0);
}

int	webserv::onReceive() //read message => Disconnect or other
{
	char buffer[4096];
	string	buff;
	int len = 0;
	int tlen = 0;
	while (1)
	{
		len = recv(m[isock].fd, buffer, 4096, 0);
		if (len <= 0)
			break;
		tlen += len;
		buff.append(buffer, len);
		if (len < (int)sizeof(buffer) || buff.find("\r\n\r\n") != std::string::npos)
			break;
	}
	buff.push_back('\0');
	if (len < 0)
		return (cerr << "recv() error" << endl, 1);
	else if (tlen == 0)
		onDisconnect();
	else
	{
		_req.push_back(Request(buff.c_str()));
		// _req.back().printRequest();
	}
	return (0);
}

int webserv::handleRequests(Request req)
{
	int code = 0;
	if (_req.empty())
		return (1);

	string method = req.getMethod();
	_cookie.clear();
	redirect = req.getPath();

	// req.printRequest(); cout << endl; cout << endl;
	sessionId = "";
	map<string, string>	gotCookies = req.getCookies();
	if (!gotCookies.empty())
	{
		map<string, string>::iterator it = gotCookies.find("sessionId");
		if (it != gotCookies.end())
			sessionId = it->second;
	}

	if (method == "GET")
	{
		if (req.getPath() == "./home")
			return (onSend(c["default"]["Home"].getStr(), "200", 0));
		code = req.handleGET();
	}
	else if (method == "HEAD")
		code = req.handleGET();
	else if (method == "POST" && req.getPath() == "./login")
	{
		code = handleLOGINnnn(req.getBody());
		cout << req.getBody() << endl;
	}
	else if (method == "POST" && req.getPath() == "./theme-toggle")
	{
		// I'm relocating this bs dw
		code = 200;
		string	theme_value = "dark";
		if (!gotCookies.empty())
		{
			map<string, string>::iterator it = gotCookies.find("theme");
			if (it != gotCookies.end())
			{
				if (it->second == "dark")
					theme_value = "deleted";
			}
		}
		_cookie.push_back("Set-Cookie: ");
		_cookie.push_back("theme=" + theme_value);
		User* found_user = session_user_exist();
		if (found_user)
		{
			found_user->toggleTheme();
			cout << found_user->getTheme() << endl;
		}
	}
	else if (method == "POST")
		code = req.handlePOST();
	else if (method == "DELETE")
		code = req.handleDELETE();
	else
		code = 405;

	// cout << redirect << endl;
	ostringstream oss;
	oss << code;
	if (code == 0)
		return (onSend("200", 0));
	if (code == 1)
	{
		req.execPy(m[isock].fd, req.getPath());
		onDisconnect();
		return (0);
	}
	if (code == 7)
		return (onSend("Data/sys/usr_taken.json", "200", 0));
	else if (code == 8)
		return (onSend("Data/sys/scss.json", "302", 0));
	else if (code >= 400)
		return (onSendErr(oss.str(), 0));
	else if (code >= 300)
		return (onSend(redirect, oss.str(), 0));
	else if (code >= 200)
		return (onSend(req.getPath(), oss.str(), 0));
	else
		return (onSendErr("500", 0));
}

int webserv::run_error_handling(short ev)
{
	if (ev == 0) //not me
		return (0);
	if (ev & (POLLERR | POLLNVAL))
	{
		cerr << "revents failed in run" << endl;
		return (1);
	}
	if (ev & POLLHUP)
	{
		onDisconnect();
		return (0);
	}
	int co = false; //new connection?
	for (vector<int>::iterator it = sl.begin(); it != sl.end(); it++)
	{
		if (m[isock].fd == *it) //new connection
		{
			co = true;
			onConnect(*it);
		}
	}
	if (co == false) //receive msg
		onReceive();
	for (unsigned int i = 0; i < _req.size(); i++)
	{
		if (handleRequests(_req[i]) == 0)
		{
			_req.erase(_req.begin());
			i--;
		}
	}
	return (0);
}

int webserv::run()
{
	errno = 0;
	int cw = 0; //clients waiting
	while (1) //beautiful server
	{
		cw = poll(m.data(), m.size(), (1 * 60 * 1000)); //time is 1min but default should be in config
		if (cw < 0)
			return (cerr << "Poll failed" << endl, 1);
		if (cw == 0)
			return (cout << "server timeout (programmed)" << endl, 0);
		for (isock = 0; isock < (int)m.size(); isock++) //check connection belongs to who
		{
			// short ev = m[isock].revents;
			if (run_error_handling(m[isock].revents) != 0)
				return (1);
		}
	}
	return (0);
}

// GETTERS
vector<Request> webserv::getRequest()
{
	return _req;
}
