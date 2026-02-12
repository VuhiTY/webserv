
#include "webserv.hpp"

//"0.0.0.0", 54000 => default values to put in config
//Ipa is useless, port is used and should be reusable, need to save every res and all their binded s
webserv::webserv(ConfigC config) : c(config)
{
	if (c.getType() != ConfigC::MAP)
		throw ExInvalidConfig();
	map<string, ConfigC>& m = c.getMap();
	if (m.empty())
		throw ExInvalidConfig();
	map<string, ConfigC> d = m.at("default").getMap();//check for more needed parameters
	vector<ConfigC> cp = m.at("port").getArr();
	if (m["port"].getType() != ConfigC::ARR)
		throw ExInvalidConfig();
	vector<string> p;
	for (vector<ConfigC>::iterator it = cp.begin(); it != cp.end(); it++)
	{
		if ((*it).getType() != ConfigC::STR)
			throw ExInvalidConfig();
		p.push_back((*it).getStr());
	}//missing default/special config
	for (vector<string>::iterator it = p.begin(); it != p.end(); it ++)
	{
		if (init(*it))
			continue ;
		cout << (*it) << " initialised successfully" << endl;
	}
	if (pl.empty())
		throw ExInvalidConfig();
		//run();
	//catch (...) {}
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
	if (0 > getaddrinfo(NULL, p.c_str(), &hints, &(res[p])))//dont forget to freeaddr//NULL can be replaced by "localhost"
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
	/*if (res)
		freeaddrinfo(res);*/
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
		//fcntl(ns, F_SETFL, fcntl(ns, F_GETFL) | O_NONBLOCK); //makes socket non blocking
		pollfd add;
		add.fd = ns;
		add.events = POLLIN;
		add.revents = 0;
		m.push_back(add);
		cout << "new connection added successfully -> " << ns << "-" << m.size() << endl;
	}
	return (0);
}

int	webserv::onDisconnect(int &i) //remove socket from master[]
{
	cout << "Disconnect" << endl; //ERROR NOT TRIGGERED
	close(m[i].fd);
	vector<pollfd> n;
	for (int k = 0; k < (int)m.size(); k++)
	{
		if (i != k)
			n.push_back(m[k]);
	}
	i--;
	m = n;
	return (0);
}

int	webserv::onReceive(int &i) //read message => Disconnect or other
{
	char buffer[4096];
	int len = recv(m[i].fd, buffer, 4096, 0);
	buffer[len] = '\0';
	/*cout << "HIIIH" << endl;
	cout << "n: " << len << endl;*/
	if (len < 0)
		return (cerr << "recv() error" << endl, 1);
	else if (len == 0)
		onDisconnect(i);
	else
	{
		try
		{
			HTTParse(buffer);
			handleRequests(i);
			_req.erase(_req.begin());
		}
		catch(const std::exception& e)
		{
			std::cerr << e.what() << '\n';
			return (1);
		}
	}
	return (0);
}

int	webserv::onSend(int &i) //send message to client
{
	/*std::ostringstream tmp;
	tmp << "<h1>mamamiiiiia<h1>";
	string content = tmp.str();*/

	std::ifstream f("Data/Title.html");
	std::string content;
	if (f)
	{
		std::ostringstream ss;
	// Read entire file into stringstream
		ss<<f.rdbuf();
	// Convert to string
		content = ss.str();
	}
    std::ostringstream oss;
    oss << "HTTP/1.1 200 OK\r\n";
    oss << "Cache-Control: no-cache, private\r\n";
    oss << "Content-Type: text/html\r\n"; //needs to be modified for content
    oss << "Content-Length: " << content.size() << "\r\n";
    // oss << "Connection: close\r\n";
    oss << "\r\n";
    oss << content;
    string msg = oss.str(); //temporary easy html => needs to read from real html

	int bs = send(m[i].fd, msg.c_str(), msg.size(), 0);
	if (bs < (int)msg.size())
		cout << "Issue with send" << endl;

	onDisconnect(i);
	return (0);
}

// onSend but you can specify the file you want to send
int webserv::onSend(int& i, string file)
{
	std::ifstream f(file.c_str());
	std::string content;
	if (f)
	{
		std::ostringstream ss;
	// Read entire file into stringstream
		ss<<f.rdbuf();
	// Convert to string
		content = ss.str();
	}

	ostringstream oss;
    //oss << "HTTP/1.1 404 Not Found\r\n";
    oss << "HTTP/1.1 200 OK\r\n";
    string ext = getExtension(file);
    if (ext == ".css")
        oss << "Content-Type: text/css\r\n";
    else if (ext == ".html")
        oss << "Content-Type: text/html; charset=utf-8\r\n";
    else if (ext == ".ico")
        oss << "Content-Type: image/x-icon\r\n";
    else
        oss << "Content-Type: image/gif\r\n";
    oss << "Connection: close\r\n"
        << "\r\n"; // end of headers
	/*ostringstream oss;
    //oss << "HTTP/1.1 404 Not Found\r\n";
    oss << "HTTP/1.1 200 OK\r\n";
	if (file.find_last_of(".css") >= 0)
    	oss << "Content-Type: text/css\r\n";
	else if (file.find_last_of(".html"))
    	oss << "Content-Type: text/html\r\n";
	else
		oss << "Content-Type: image/gif\r\n";
    oss << "Connection: close\r\n"
		<< "\r\n"; // end of headers*/

	if (content.empty())
		oss << "<h1>wtf\?\?</h1>";
	else
		oss << content;

	string html = oss.str();

	int wr = write(m[i].fd, html.data(), html.size());
	if (wr < static_cast<int>(html.size()))
		cerr << "write error" << endl;

	onDisconnect(i);
	return (0);
}

string webserv::HTTParseElement(char*& buf)
{
	string element;

	// calls for headers
	if (*buf == '\n')
	{
		buf++;
		if (!*buf || *buf == '\n')
			return ("EOF");

		// there should be a new header to add
		while (*buf && *buf != '\n')
		{
			element += *buf;
			buf++;
		}
		return (element);
	}

	// calls for the first line of the request
	while (*buf && *buf != ' ' && *buf != '\n')
	{
		element += *buf;
		buf++;
	}
	if (*buf != '\n')
		buf++;
	return (element);
}

void webserv::HTTParse(char* buf)
{
	if (!(*buf))
		throw std::invalid_argument("wtf??");

	Request nreq;
	// first call returns method
	nreq.setMethod(HTTParseElement(buf));

	// second call returns path
	nreq.setPath(HTTParseElement(buf));

	// third call returns HTTP version
	nreq.setHTTPVersion(HTTParseElement(buf));

	// subsequent calls return headers

	if (!*buf)
		return;
	nreq.addHeader(HTTParseElement(buf));

	while (*buf)
	{
		if (!buf[1] || std::isspace(buf[1]))
			break;
		nreq.addHeader(HTTParseElement(buf));
	}

	// adjusting path
	string path = nreq.getPath();
	while (static_cast<int>(path.find("%20")) != -1)
		path.replace(path.find("%20"), 3, " ");
	nreq.setPath("." + path);

	_req.push_back(nreq);
}

int webserv::run()
{
	errno = 0;
	int cw = 0; //clients waiting
	while (1) //beautiful server
	{
		cw = poll(m.data(), m.size(), (1 * 60 * 1000)); //time is 1min but default should be in config
		if (cw < 0)
		{ return (cerr << "Poll failed" << endl, 1); }
		if (cw == 0)
		{ return (cout << "server timeout (programmed)" << endl, 0); }
		for (int i = 0; i < (int)m.size(); i++) //check connection belongs to who
		{
			short ev = m[i].revents;
			if (ev == 0)//not me
				continue ;
			if (ev & (POLLERR | POLLNVAL))
			{
				cerr << "revents failed in run" << endl;
				return (1);
			}
			if (ev & POLLHUP)
			{
				onDisconnect(i);
				continue;
			}
			int co = false; //new connection?
			for (vector<int>::iterator it = sl.begin(); it != sl.end(); it++)
			{
				if (m[i].fd == *it) //new connection
				{
					co = true;
					onConnect(*it);
				}
			}
			if (co == false) //receive msg
				onReceive(i);
		}
	}
	return (0);
}

// GETTERS
vector<Request> webserv::getRequest()
{
	return _req;
}
