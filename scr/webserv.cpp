
#include "webserv.hpp"

//"0.0.0.0", 54000 => default values to put in config
webserv::webserv(const string ipAddress, string port) : ipa(ipAddress), p(port), res(NULL) {}

int	webserv::init()
{
	s = socket(AF_INET, SOCK_STREAM, 0);
	//s = socket(AF_INET, SOCK_STREAM | SOCK_NONBLOCK, 0);//linux only
	if (s < 0)
		return (cerr << "socket() failed in init" << endl, 1);
	int on = 1;
	int err = setsockopt(s, SOL_SOCKET,  SO_REUSEADDR, (char *)&on, sizeof(on));
	if (err < 0)
		return (close(s), cerr << "reusable sockets failed in init" << endl, 1);
	hints.ai_flags     = AI_PASSIVE;
	hints.ai_protocol  = 0;
	hints.ai_addrlen   = 0;
	hints.ai_addr      = NULL;
	hints.ai_canonname = NULL;
	hints.ai_next      = NULL;
	hints.ai_family = AF_INET;//check if settings are correct
	hints.ai_socktype = SOCK_STREAM;
	err = getaddrinfo(NULL, p.c_str(), &hints, &res);//dont forget to freeaddr
	if (err < 0)
		return (close(s), cerr << "getaddrinfo() failed in init" << endl, 1);
	err = bind(s, res->ai_addr, res->ai_addrlen);
	if (err < 0)
		return (close(s), freeaddrinfo(res), cerr << "bind() failed in init" << endl, 1);
	err = listen(s, SOMAXCONN);
	if (err < 0)
		return (close(s), freeaddrinfo(res), cerr << "listen() failed in init" << endl, 1);
	fcntl(s, F_SETFL, fcntl(s, F_GETFL) | O_NONBLOCK);//for mac
	pollfd add;
	add.fd = s;
	add.events = POLLIN;
	add.revents = 0;
	m.push_back(add);//push_back the full pollfd struct
	return (0);
}

webserv::~webserv()
{
	for (size_t k = 0; k < m.size(); k++)
	{
		if (m[k].fd > 0)
			close(m[k].fd); // >:D 
	}
	if (res)
		freeaddrinfo(res);
}

int	webserv::onConnect()//adds new socket to master[]
{
	int ns = 1;
	while (ns >= 0)//handles every connection in one go
	{
		ns = accept(s, NULL, NULL);
		if (ns < 0)
		{
			if (errno != EWOULDBLOCK)
				cout << "Invalid connection" << endl;
			break ;
		}
		// fcntl(ns, F_SETFL, fcntl(ns, F_GETFL) | O_NONBLOCK);//makes socket non blocking
		pollfd add;
		add.fd = ns;
		add.events = POLLIN;
		add.revents = 0;
		m.push_back(add);
		cout << "new connection added successfully -> " << ns << "-" << m.size() << endl;
	}
	return (0);
}

int	webserv::onDisconnect(int i)//remove socket from master[]
{
	cout << "Disconnect" << endl;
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

int	webserv::onReceive(int i)//read message => Disconnect or other
{
	char buffer[4096];
	int len = recv(m[i].fd, buffer, 4096, 0);
	if (len < 0)
		return (cerr << "recv() error" << endl, 1);
	else if (len == 0)
		onDisconnect(i);
	else
	{
		buffer[len] = '\0';

		try
		{
			HTTParse(buffer);
			onSend(i);
		}
		catch(const std::exception& e)
		{
			std::cerr << e.what() << '\n';
			return (1);
		}
	}
	return (0);
}

int	webserv::onSend(int i)//send message to client
{
	std::ostringstream tmp;
	tmp << "<h1>mamamiiiiia</h1>";
	string content = tmp.str();

    std::ostringstream oss;
    oss << "HTTP/1.1 200 OK\r\n";
    oss << "Cache-Control: no-cache, private\r\n";
    oss << "Content-Type: text/html\r\n";//needs to be modified for content
    oss << "Content-Length: " << content.size() << "\r\n";
    oss << "\r\n";
    oss << content;
    string msg = oss.str();//temporary easy html => needs to read from real html

	int bs = send(m[i].fd, msg.c_str(), msg.size(), 0);
	if (bs < (int)msg.size())
		cout << "Issue with send" << endl;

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
	_req.push_back(nreq);
}

int webserv::run()
{
	errno = 0;
	int cw = 0;//clients waiting
	while (1)//beautiful server
	{
		cw = poll(m.data(), m.size(), (1 * 60 * 1000));//time is 1min but default should be in config
		if (cw < 0)
		{ return (cerr << "Poll failed" << endl, 1); }
		if (cw == 0)
		{ return (cout << "server timeout (programmed)" << endl, 0); }
		for (int i = 0; i < (int)m.size(); i++)//check connection belongs to who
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
				cerr << "device has been disconnected" << endl;
				return (1);
			}
			if (m[i].fd == s)//new connection
				onConnect();
			else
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
