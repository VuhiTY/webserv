
#include "../inc/webserv.hpp"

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
		{ close(m[k].fd); }// >:D 
	}
	if (res)
		freeaddrinfo(res);
}

int webserv::run()
{
	errno = 0;
	int err = 0;
	bool running = true;
	while (running)//POLL IS IN TESTING AND IS EWWWWWWWW but it works.
	{
		err = poll(m.data(), m.size(), (3 * 60 * 1000));//time is 3min but default should be in config
		if (err < 0)
		{
			cout << "Poll failed in run" << endl;
			running = false;
			break ;
		}
		if (err == 0)
			break ;//could kill running too btw
		for (int i = 0; i < (int)m.size(); i++)//check connection belongs to who
		{
			if (m[i].revents == 0)//not me
				continue ;
			if (m[i].revents == POLLERR)
			//if (m[i].revents != POLLIN)//HUHH
			{
				cout << "revents failed in run" << endl;
				running = false;
				break ;
			}
			if (m[i].fd == s)//new connection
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
					//fcntl(ns, F_SETFL, fcntl(ns, F_GETFL) | O_NONBLOCK);//makes socket non blocking
					pollfd add;
					add.fd = ns;
					add.events = POLLIN;
					add.revents = 0;
					m.push_back(add);
					cout << "new connection added successfully -> " << ns << "-" << m.size() << endl;
				}
			}
			else//recieve msg
			{
				char buffer[4096];
				int len = recv(m[i].fd, buffer, 4096, 0);
				if (len < 0)
				{
					cout << "error" << endl;
					return (1);//temporary
				}
				else if (len == 0)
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
				}
				else
				{
					buffer[len] = '\0';
					len++;
					std::cout << buffer << std::endl;
					int bs = send(m[i].fd, "HTTP/1.1 200 OK\r\n", len, 0);
					if (bs < len)
						cout << "Issue with send" << endl;
				}
			}
		}
	}
	return (running);
}

int	main(int ac, char **av)// D:< *stab stab*
{
	(void)av;
	if (ac < 2)
		cout << "No config file -> default path" << endl;
	webserv	serv("0.0.0.0", "54000");//handle errors with exceptions ?
	if (serv.init())
		return (1);
	serv.run();
	return (0);
}