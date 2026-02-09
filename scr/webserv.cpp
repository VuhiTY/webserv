
#include "../inc/webserv.hpp"
#include "../inc/webconfig.hpp"
#include<iostream>
#include<fstream>
#include<sstream>
#include<string>//flemme de deplacer pour l'instant c tout 

//"0.0.0.0", 54000 => default values to put in config
//Ipa is useless, port is used and should be reusable, need to save every res and all their binded s
webserv::webserv(const string ipAddress, string port) : ipa(ipAddress), p(port), res(NULL) {}
int	webserv::init()//implement multiple ports pls
{
	s = socket(AF_INET, SOCK_STREAM, 0);
	//s = socket(AF_INET, SOCK_STREAM | SOCK_NONBLOCK, 0); //linux only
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
	hints.ai_family = AF_INET; //check if settings are correct
	hints.ai_socktype = SOCK_STREAM;
	err = getaddrinfo(NULL, p.c_str(), &hints, &res);//dont forget to freeaddr//NULL is the server name .config
	if (err < 0)
		return (close(s), cerr << "getaddrinfo() failed in init" << endl, 1);
	err = bind(s, res->ai_addr, res->ai_addrlen);
	if (err < 0)
		return (close(s), freeaddrinfo(res), cerr << "bind() failed in init" << endl, 1);
	err = listen(s, SOMAXCONN);
	if (err < 0)
		return (close(s), freeaddrinfo(res), cerr << "listen() failed in init" << endl, 1);
	fcntl(s, F_SETFL, fcntl(s, F_GETFL) | O_NONBLOCK); //for mac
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
		{ close(m[k].fd); } // >:D 
	}
	if (res)
		freeaddrinfo(res);
}

int	webserv::onConnect() //adds new socket to master[]
{
	int ns = 1;
	while (ns >= 0) //handles every connection in one go
	{
		ns = accept(s, NULL, NULL);
		if (ns < 0)
		{
			if (errno != EWOULDBLOCK)
				cout << "Invalid connection" << endl;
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
	cout << "Disconnect" << endl;//ERROR NOT TRIGGERED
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
	/*cout << "HIIIH" << endl;
	cout << "n: " << len << endl;*/
	if (len < 0)
	{ return (cerr << "recv() error" << endl, 1); }
	else if (len == 0)
	{ onDisconnect(i); }
	else
	{
		buffer[len] = '\0';
		len++;
		cout << "\"" << buffer << "\"" << endl;
		onSend(i);
	}
	return (0);
}
int	webserv::onSend(int &i) //send message to client
{
	/*std::ostringstream tmp;
	tmp << "<h1>mamamiiiiia<h1>";
	string content = tmp.str();*/

	std::ifstream f("Title.html"); 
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
		{ return (cerr << "Poll failed" << endl, 1); }
		if (cw == 0)
		{ return (cout << "server timeout (programmed)" << endl, 0); }
		for (int i = 0; i < (int)m.size(); i++) //check connection belongs to who
		{
			if (m[i].revents == 0) //not me
			{ continue ; }
			if ((m[i].revents & POLLHUP) || (m[i].revents & POLLRDHUP))
				cout << "disco2" << endl;
			if (m[i].revents & POLLERR)
			//if (m[i].revents != POLLIN)//HUHH
			{ return (cerr << "revents failed in run" << endl, 1); }
			if (m[i].fd == s) //new connection
			{ onConnect(); }
			else //receive msg
			{ onReceive(i); }
		}
	}
	return (0);
}

int	main(int ac, char **av) // D:< *stab stab*
{
	webconfig	parser;//.json => map<string, string>

	if (ac < 2)
		cout << "No config file -> default path" << endl;
	else
		parser.up_path(av[1]);

	int err = 0;
	ConfigC config = parser.parse(err);
	if (err)
		return (err);
	(void)config;

	/*int a = config.getArr()[0].getMap()["id"].getNum();
	int b = config[0]["id"].getNum();
	cout << a << " = " << b << endl;*/

	webserv	serv("0.0.0.0", "54000");//handle errors with exceptions ?
	if (serv.init())
		return (1);
	serv.run();
	return (0);
}