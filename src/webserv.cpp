
#include "webserv.hpp"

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
	codes = html.parse(e);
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

string	webserv::headerMaker(string c, size_t l)
{
	(void)l;
	std::ostringstream oss;
	if (codes.getMap().find(c) == codes.getMap().end())
		return (cout << "wrong code (not in the html_codes.json file)" << endl, onSendErr("500"), oss.str());
	oss << "HTTP/1.1 " << c << " " << codes[c].getStr() << "\r\n";
	oss << "Cache-Control: no-cache, private\r\n";
	oss << "Content-Type: text/html; charset=utf-8\r\n";
	// oss << "Content-Length: " << l << "\r\n";
	oss << "Connection: close\r\n";
	oss << "\r\n";
	return (oss.str());
}

string	webserv::headerMaker(string c, string x, size_t l)
{
	(void)l;
	std::ostringstream oss;
	if (codes.getMap().find(c) == codes.getMap().end())
		return (cout << "wrong code (not in the html_codes.json file)" << endl, onSendErr("500"), oss.str());
	oss << "HTTP/1.1 " << c << " " << codes[c].getStr() << "\r\n";
	oss << "Cache-Control: no-cache, private\r\n";
	/*oss << "Authorization: Digest uname=<uname>,"
		<< "psw=<psw>\r\n"*/
	if (x == ".css")
    	oss << "Content-Type: text/css\r\n";
	else if (x == ".html")
    	oss << "Content-Type: text/html; charset=utf-8\r\n";
	else if (x == ".ico")
		oss << "Content-Type: image/x-icon\r\n";
	else
		oss << "Content-Type: image/gif\r\n";
	// oss << "Content-Length: " << l << "\r\n";
	oss << "Connection: close\r\n";
	oss << "\r\n";
	return (oss.str());
}

int	webserv::onSendErr(string c) // cuz nilde is crying
{
	std::ostringstream oss;
	std::string filename = "Data/errors_html/" + c + ".html";
	std::ifstream f(filename.c_str());
	if (f.fail())
		return (std::cerr << "no error.html found !!!" << endl, 1);
	std::string content;
	if (f)
	{
		std::ostringstream ss;
		ss << f.rdbuf();
		content = ss.str();
	}
	oss << headerMaker(c, content.size());
	if (oss.str().empty())
		return (1);
	oss << content;
	string msg = oss.str();
	int bs = send(m[isock].fd, msg.c_str(), msg.size(), 0);
	if (bs < (int)msg.size())
		cout << "Issue with send" << endl;
	onDisconnect();
	return (0);
}

int	webserv::onSendC(string co) //send message to client
{
	map<string, ConfigC> ugly = c.get<map<string, ConfigC> >();
	map<string, ConfigC> d = ugly.at("default").get<map<string, ConfigC> >();
	string path = d.at("Home").get<string>();
	std::ifstream f(path.c_str());
	std::string content;
	if (f)
	{
		std::ostringstream ss;
		ss << f.rdbuf();
		content = ss.str();
	}
	std::ostringstream oss;
	oss << headerMaker(co, content.size());
	if (oss.str().empty())
		return (1);
	oss << content;
	string msg = oss.str();
	int bs = send(m[isock].fd, msg.c_str(), msg.size(), 0);
	if (bs < (int)msg.size())
		cout << "Issue with send" << endl;
	onDisconnect();
	return (0);
}

int	webserv::onSendHEAD(string co) //send message to client
{
	map<string, ConfigC> ugly = c.get<map<string, ConfigC> >();
	map<string, ConfigC> d = ugly.at("default").get<map<string, ConfigC> >();
	string path = d.at("Home").get<string>();
	std::ifstream f(path.c_str());
	std::string content;
	if (f)
	{
		std::ostringstream ss;
		ss << f.rdbuf();
		content = ss.str();
	}
	std::ostringstream oss;
	oss << headerMaker(co, content.size());
	if (oss.str().empty())
		return (1);
	// oss << content;
	string msg = oss.str();
	int bs = send(m[isock].fd, msg.c_str(), msg.size(), 0);
	if (bs < (int)msg.size())
		cout << "Issue with send" << endl;
	onDisconnect();
	return (0);
}

int webserv::onSendHEAD(string file, string co)
{
	std::ifstream f(file.c_str());
	std::string content;
	if (f)
	{
		std::ostringstream ss;
	// Read entire file into stringstream
		ss<<f.rdbuf();

		content = ss.str();
	}	// Convert to string

	ostringstream oss;
    //oss << "HTTP/1.1 404 Not Found\r\n";
	string ext = getExtension(file);
    oss << headerMaker(co, ext, content.size());

	if (content.empty())
		oss << "<h1>wtf\?\?</h1>";
	else
		oss << content;

	string html = oss.str();

	int wr = write(m[isock].fd, html.data(), html.size());
	if (wr < static_cast<int>(html.size()))
		cerr << "write error" << endl;

	onDisconnect();
	return (0);
}

/*int	webserv::onSend() //send message to client
{
// 	std::ostringstream tmp;
// 	tmp << "<h1>mamamiiiiia<h1>";
// 	string content = tmp.str();*

	std::ifstream f("Data/Title.html");
	std::string content;
	if (f)
	{
		std::ostringstream ss;
	// Read entire file into stringstream
		ss << f.rdbuf();
	// Convert to string
		content = ss.str();
	}
	std::ostringstream oss;
	oss << "HTTP/1.1 200 OK\r\n";
	oss << "Cache-Control: no-cache, private\r\n";
	oss << "Content-Type: text/html; charset=utf-8\r\n"; //needs to be modified for content
	oss << "Content-Length: " << content.size() << "\r\n";
	// oss << "Connection: close\r\n";
	oss << "\r\n";
	oss << content;
	string msg = oss.str(); //temporary easy html => needs to read from real html

	int bs = send(m[isock].fd, msg.c_str(), msg.size(), 0);
	if (bs < (int)msg.size())
		cout << "Issue with send" << endl;

	onDisconnect();
	return (0);
}*/

// onSend but you can specify the file you want to send
int webserv::onSend(string file)
{
	std::ifstream f(file.c_str());
	std::string content;
	if (f)
	{
		std::ostringstream ss;
	// Read entire file into stringstream
		ss<<f.rdbuf();

		content = ss.str();
	}	// Convert to string

	ostringstream oss;
    //oss << "HTTP/1.1 404 Not Found\r\n";
	string ext = getExtension(file);
    oss << headerMaker("200", ext, content.size());

	if (content.empty())
		oss << "<h1>wtf\?\?</h1>";
	else
		oss << content;

	string html = oss.str();

	int wr = write(m[isock].fd, html.data(), html.size());
	if (wr < static_cast<int>(html.size()))
		cerr << "write error" << endl;

	onDisconnect();
	return (0);
}

int webserv::onSend_tst(string file, string c)
{
	std::ifstream f(file.c_str());
	std::string content;
	if (f)
	{
		std::ostringstream ss;
	// Read entire file into stringstream
		ss<<f.rdbuf();

		content = ss.str();
	}	// Convert to string

	ostringstream oss;
    //oss << "HTTP/1.1 404 Not Found\r\n";
	string ext = getExtension(file);
    oss << headerMaker(c, ext, content.size());

	if (content.empty())
		oss << "<h1>wtf\?\?</h1>";
	else
		oss << content;

	string html = oss.str();

	int wr = write(m[isock].fd, html.data(), html.size());
	if (wr < static_cast<int>(html.size()))
		cerr << "write error" << endl;

	onDisconnect();
	return (0);
}

int webserv::handleRequests(Request req)
{
	int c = 0;
	if (_req.empty())
		return (1);

	string method = req.getMethod();

	// req.printRequest();

	if (method == "GET")
	{
		switch (req.handleGET())
		{
			case -1:
				onSendErr("404");
				break;

			case 1:
				onSend_tst(req.getPath(), "200");
				break;

			case 2:
				req.execPy(m[isock].fd, req.getPath());
				onDisconnect();
				break;

			default:
				return onSendC("200");
		}
	}
	else if (method == "HEAD")
	{
		switch (req.handleGET())
		{
			case -1:
				onSendHEAD("404");
				break;

			case 1:
				onSendHEAD(req.getPath(), "200");
				break;

			case 2:
				req.execPy(m[isock].fd, req.getPath());
				onDisconnect();
				break;

			default:
				return onSendHEAD("200");
		}
	}
	else if (method == "POST")
		c = req.handlePOST();
	else if (method == "DELETE")
		c = req.handleDELETE();
	else
		c = 405;
	ostringstream oss;
	oss << c;
	if (c >= 400)
		return (onSendErr(oss.str()));
	if (c < 100)
		return (c);
	return (onSendC(oss.str()));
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
