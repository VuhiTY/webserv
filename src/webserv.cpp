#include "../inc/webserv.hpp"// RAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAh (???)

void	webserv::config_override(ConfigC& base, ConfigC& add)
{
	map<string, ConfigC>	add_map;
	switch (add.getType())
	{
		case ConfigC::MAP:
			base.setType(ConfigC::MAP);
			add_map = add.getMap();
			for (map<string, ConfigC>::iterator it = add_map.begin(); it != add_map.end(); it++)
				config_override(base[it->first], add_map[it->first]);
			return ;
		case ConfigC::ARR:
			base.setType(ConfigC::ARR);
			base.getArr() = add.getArr();
			return ;
		case ConfigC::STR:
			base.setType(ConfigC::STR);
			base.getStr() = add.getStr();
			return ;
		case ConfigC::VAL:
			base.setType(ConfigC::VAL);
			base.getNum() = add.getNum();
			return ;
	}
}

void	webserv::check_default_local(ConfigC& ld)
{
	ld.get<map<string, ConfigC> >().at("Cgi").get<double>();
	ld.get<map<string, ConfigC> >().at("Cgi-Path").get<string>();
	ld.get<map<string, ConfigC> >().at("ClientMaxBodySize").get<double>();
	ld.get<map<string, ConfigC> >().at("Listing").get<double>();
	ld.get<map<string, ConfigC> >().at("Upload").get<double>();
	ld.get<map<string, ConfigC> >().at("Method").get<vector<ConfigC> >();
}

void	webserv::check_default(ConfigC& dc)
{
	map<string, ConfigC>& d = dc.get<map<string, ConfigC> >();
		d.at("PageIsDirectory").get<string>();
		d.at("PageNotFound").get<string>();
		d.at("Database").get<string>();
		d.at("Home").get<string>();
		map<string, ConfigC> l = d.at("Location").get<map<string, ConfigC> >();
			l.at("default").get<map<string, ConfigC> >();
			check_default_local(l["default"]);
			/*for (map<string, ConfigC>::iterator it = l.begin(); it != l.end(); it++)
			{
				if (it->first == "default")
					continue ;
				ConfigC newc = l["default"];
				config_override(newc, l[it->first]);
				check_default_local(newc);
				l[it->first] = newc;
			}*/
		d["Location"].getMap() = l;
}

//"0.0.0.0", 54000 => default values to put in config
//Ipa is useless, port is used and should be reusable, need to save every res and all their binded s
webserv::webserv(ConfigC config) : c(config)
{
	pollfd stdin_fd;
	stdin_fd.fd = 0; // STDIN_FILENO
	stdin_fd.events = POLLIN;
	stdin_fd.revents = 0;
	m.push_back(stdin_fd);

	webconfig html;
	html.up_path("Data/sys/html_codes.json");
	int e = 0;
	_dir = "./";
	codes = html.parse(&e);
	map<string, ConfigC> ugly = c.get<map<string, ConfigC> >();
	check_default(ugly.at("default"));
	vector<ConfigC> cp = c.getMap().at("port").get<vector<ConfigC> >();
	for (vector<ConfigC>::iterator it = cp.begin(); it != cp.end(); it++)
	{
		ConfigC fport = c["default"];
		if (c.getMap().find((*it).get<string>()) != c.getMap().end())
			config_override(fport, c[(*it).get<string>()]);
		check_default(fport);
		c[(*it).get<string>()] = fport;
	}
	for (vector<ConfigC>::iterator it = cp.begin(); it != cp.end(); it++)
	{
		if (!init((*it).get<string>()))
			cout << (*it).getStr() << " initialised successfully" << endl;
	} //missing default/special config
	if (pl.empty())
		throw ExInvalidConfig();
	// c.toJson("test.json");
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
	if (0 > getaddrinfo("127.0.0.1", p.c_str(), &hints, &(res[p]))) //dont forget to freeaddr//NULL can be replaced by "localhost"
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
	for (size_t l = 0; l < _usr.size(); l++)
		_usr[l].save("Data/users/");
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
	if (access("tempo.bin", F_OK) == 0)
		std::remove("tempo.bin");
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
	}
	return (0);
}

int	webserv::onDisconnect() //remove socket from master[]
{

	// cout << "Disconnected " << m[isock].fd << endl; //ERROR NOT TRIGGERED
	map<int, time_t>::iterator check = _timeout.find(m[isock].fd);
	if (check != _timeout.end())
		_timeout.erase(check);
	close(m[isock].fd);
	vector<pollfd>	n;
	vector<int>		ni;
	for (int k = 0; k < (int)m.size(); k++)
	{
		if (isock != k)
			n.push_back(m[k]);
	}
	isock--;
	m = n;
	return (0);
}

void webserv::timeout()
{
	// return ;
	// map<int, time_t>::iterator it = _timeout.begin();
	// time_t time = std::time(NULL);
	// while (it != _timeout.end())
	// {
	// 	//time_t time = std::time(NULL);
	// 	if (time - it->second > FD_TIMEOUT)
	// 	{
	// 		for (vector<pollfd>::iterator it2 = m.begin(); it2 != m.end(); it2++)
	// 		{
	// 			if (it2->fd == it->first)
	// 			{
	// 				//cout << C::y << "wanna time out" << C::e << endl;
	// 				vector<Request>::iterator reqit = _req.begin();
	// 				while (reqit != _req.end())
	// 				{
	// 					if (reqit->getSock().fd == it2->fd)
	// 						break;
	// 					reqit++;
	// 				}
	// 				if (reqit != _req.end())
	// 					break;

	// 				cout << C::y1 << "TIMED OUT" << C::e << endl;
	// 				Request req(*it2);
	// 				req.setCode(408);
	// 				req.getSock().events |= POLLOUT;
	// 				_req.push_back(req);
    time_t now = std::time(NULL); // ← calculé UNE fois, pas à chaque itération

    map<int, time_t>::iterator it = _timeout.begin();
    while (it != _timeout.end())
    {
        if (now - it->second <= FD_TIMEOUT)
        {
            ++it;
            continue;
        }

        int fd = it->first;

        // Vérifie si ce fd a déjà une Request active → skip (fix faux positifs keep-alive CGI)
        bool already_handled = false;
        for (vector<Request>::iterator reqit = _req.begin(); reqit != _req.end(); ++reqit)
        {
            if (reqit->getSock().fd == fd)
            {
                already_handled = true;
                break;
            }
        }

        if (!already_handled)
        {
            for (vector<pollfd>::iterator it2 = m.begin(); it2 != m.end(); ++it2)
            {
                if (it2->fd == fd)
                {
                    Request req(*it2);
                    req.setCode(408);
                    req.getSock().events |= POLLOUT;
                    _req.push_back(req);
                    it2->events |= POLLOUT;
                    break;
                }
            }
        }

        ++it;
    }
}

/*static int	ConLen(string buff)
{
	stringstream ss;
	string	cl = "Content-Length:";
	int		d = -1;
	size_t	pos = buff.find(cl);
	if (pos != string::npos)
	{
		pos += cl.length();
		if (buff[pos] == ' ' || (buff[pos] <= '9' && buff[pos] >= '0'))
		{
			if (buff[pos] == ' ')
				pos++;
			for (size_t l = pos; l < buff.size() && (buff[l] <= '9' && buff[l] >= '0'); l++)
				ss << buff[l];
			ss >> d;
		}
	}
	return (d);
}*/

int webserv::onReceive(Request& req) // read message and put it into request
{
	char buffer[4096];

	int len = recv(m[isock].fd, buffer, sizeof(buffer), 0);
	if (len < 0)
			return 1;
	if (len == 0)
		onDisconnect();
	//size_t oldsize = req.getBuff().size();
	req.getBuff().append(buffer, len);
	//cout << "'" << req.getBuff() << "'" << endl;

	if (req.getHeaderEnd() == string::npos)
	{
		req.setHeaderEnd(req.getBuff().find("\r\n\r\n"));
		//cout << "'" << req.getBuff() << "'" << endl;
		if (req.getHeaderEnd() != string::npos)
			req.HTTParse();
		//parse headers pls
	}
	size_t headerEnd = req.getHeaderEnd();
	if (headerEnd != string::npos)// Header is complete, parse body progressively
	{
		//cout << "Request keeps still: " << req.getBuff().size() << endl;
		if (req.getBodySize() != string::npos && req.getBodySize() == 0)
			return (req.complete(), 0);
		return(req.parseChunked());
	}
	return (1);
}

string webserv::getSp()
{
	int fd = m[isock].fd;
    sockaddr_in addr;
    socklen_t len = sizeof(addr);

    if (getsockname(fd, (sockaddr*)&addr, &len) == -1)
        return NULL;

    int port = ntohs(addr.sin_port);
	ostringstream oss;
	oss << port;
	return (oss.str());
}

int webserv::handleRequests(Request& req)
{
	_cookie.clear();// Reset cookies
	sessionId.clear();
	int retbody = true;
	if (req.getCode() == 0)
	{
		sessionId = map_find(req.getCookies(), "sessionId", "");
		if (!session_user_exist())
		{
			map<string, string>	cook = req.getCookies();
			for (map<string, string>::iterator it = cook.begin(); it != cook.end(); it++)
			{
				if (it->first == "theme")
					continue ;
				string	content = "Set-Cookie: ";
				content += it->first;
				content += "=";
				content += it->second;
				content += "; Max-Age=0; Path=/";
				_cookie.push_back(content);
			}
		}// clears non-theme cookies upon respawn

		try
		{
			req.setCode(req.isvalid());
			if (req.getCode() != 0)
				cout << "invalid request?" << endl;
			if (req.getCode() == 0)
				req.setCode(handlePATH(req, retbody));
		}
		catch (...)
		{
			req.setCode(405);
		}
	}

	ostringstream oss;
	oss << req.getCode();
	if (req.getCode() == 1)
	{
		//req.setCode(2);
		return (1);
	}
	//cout << C::y << "Execution of method returned '" << redirect << "' : " << req.getCode() << C::e << endl;
	if (req.getCode() == 2)
	{
		//_cgi.push_back(req.execPy(m[isock].fd, redirect));
		//onDisconnect();
		if (req.getSentSize() == 0)
		{
			//string ext = getExtension(file);
			string file = "tempo.bin";
			std::ifstream f(file.c_str(), std::ios::binary);
			string content;
			if (f)
			{
				ostringstream ss;
				ss << f.rdbuf();
				content = ss.str().data();
				string target = "Status:";
				size_t found = content.find(target);
				if (found != string::npos)
					content.replace(found, target.size(), req.getHTTPVersion());
				target = "\r\n\r\n";
				found = content.find(target);
				if (found != string::npos)
				{
					ostringstream    oss;
					oss << "Content-Length: " << content.size() - (found + target.size()) << "\r\n";
					cout << "cgi sendback = " << oss.str() << endl;
					content.insert(found + 2, oss.str());
				}
				/*std::ofstream conthing("yaya", std::ios::binary);
				conthing << content;*/
			}// Convert to string
			req.setToSend(content);
		}
		// cout << "TO : " << m[isock].fd << "\n'" << req.getToSend().data() << "' -" << req.getToSend().size() << endl;
		int wr = send(m[isock].fd, req.getToSend().data(), req.getToSend().size(), 0);
		if (wr < 0)
			cerr << "write error" << endl;
		cout << "again " << wr << "/" << req.getToSend().size() << endl;
		if (wr < static_cast<int>(req.getToSend().size()))
		{
			req.sizeSent(wr);
			req.getToSend().erase(0, req.getSentSize());
			return (1);
		}
		req.sizeSent(wr);
		return (0);
	}
	if (req.getCode() >= 400)
		return (onSendErr(oss.str(), retbody, req));
	else if (req.getCode() >= 200)
		return (onSend(redirect, oss.str(), retbody, req));
	else
		return (onSendErr("500", retbody, req));
}

int webserv::run_error_handling(short ev)
{
    if (ev == 0) //not me
        return (1);
    if (ev & (POLLERR | POLLNVAL))
    {
        cerr << "revents failed in run" << endl;
        return (2);
    }
    if (ev & POLLHUP)
    {
        onDisconnect();
        return (1);
    }
    return (0);
}

int webserv::run_execution()
{
	int co = false; //new connection?
	for (vector<int>::iterator it = sl.begin(); it != sl.end(); it++)
	{
		if (m[isock].fd == *it) //new connection
		{
			co = true;
			onConnect(*it);
			//_timeout[it->getSock().fd] = std::time(NULL);
		}
	}
	if (co == false) //receive msg
	{
		bool newreq = false;
		vector<Request>::iterator it;
		for (it = _req.begin(); it != _req.end(); it++)
		{
			if (it->getSock().fd == m[isock].fd)
				break;
		}
		if (it == _req.end())
		{
			_req.push_back(Request(m[isock]));
			it = _req.end();
			it--;
		}

		if (!(it->getSock().events & POLLOUT))
		{
			if (!it->isComplete())
			{
				newreq = true;
				onReceive(*it);
			}
			if (it->isComplete())
			{
				m[isock].events |= POLLOUT;
				it->getSock().events |= POLLOUT;
				//it->HTTParse();
			}
		}
		if (newreq == false && (it->getSock().events & POLLOUT) && handleRequests(*it) == 0)
		{
			if (m[isock].events & POLLOUT)
				m[isock].events -= POLLOUT; // removing POLLOUT so poll doesnt loop on this socket anymore
			if (it->getSock().events & POLLOUT)
				it->getSock().events -= POLLOUT;
			if (it->getHeaders().find("Connection") != it->getHeaders().end())
			{
				if (it->getHeaders().find("Connection")->second == "close")
					onDisconnect();
				//_timeout[it->getSock().fd] = std::time(NULL);
			}
			else if (it->getCode() == 408)
				onDisconnect();
			else
				_timeout[it->getSock().fd] = std::time(NULL); // setting time of request completion for timeout
			_req.erase(it);
			return 0;
		}
	}
	return 0;
}

int webserv::run()
{
	char buffer[10];
	ssize_t n = 0;
	errno = 0;
	int cw = 0; //clients waiting
	while (1) //beautiful server
	{
		cw = poll(m.data(), m.size(), (FD_TIMEOUT * 1000)); //time is 1min but default should be in config
		if (cw < 0)
			return (cerr << "Poll failed" << endl, 1);
		if (cw == 0)
		{
			timeout();
			continue ;
		}
		for (isock = 0; isock < (int)m.size(); isock++) //check errors in pollfds
		{
			if (m[isock].fd == 0 && (m[isock].revents & POLLIN))
			{
				n = read(0, buffer, sizeof(buffer) - 1);
				if (n > 0)
				{
					buffer[n] = '\0';
					if (n == 2 && buffer[0] == 'a' && buffer[1] == '\n')
					{
						cout << "Stopping server..." << endl;
						return (0);
					}
				}
				continue ;
			}
			if (!_cgi.empty())
				cgiCheck();
			int st = run_error_handling(m[isock].revents);
            if (st == 2)
                return (1);
            if (st == 1 || run_execution() == 1)
                continue;
			timeout();
		}
	}
	return (0);
}

// GETTERS
vector<Request> webserv::getRequest()
{
	return _req;
}
