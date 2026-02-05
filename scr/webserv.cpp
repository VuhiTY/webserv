/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   webserv.cpp                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: saqupo <saqupo@student.42.fr>              +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/02/04 17:19:04 by saqupo            #+#    #+#             */
/*   Updated: 2026/02/05 22:39:14 by saqupo           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../inc/webserv.hpp"

//"0.0.0.0", 54000 => default values to put in config
webserv::webserv(const string ipAddress, string port) : ipa(ipAddress), p(port) {}
int	webserv::init()
{
	int err = 0;
	s = socket(AF_INET, SOCK_STREAM, 0);
	if (s < 0)
		perror("socket() failed in init");
	int on = 1;
	err = setsockopt(s, SOL_SOCKET,  SO_REUSEADDR, (char *)&on, sizeof(on));
	if (err < 0)
		perror("reusable sockets failed in init");
	//err = ioctl(s, FIONBIO, (char *)&on);//nonblocking socket setter unallowed?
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
		perror("getaddrinfo() failed in init");
	err = bind(s, res->ai_addr, res->ai_addrlen);
	if (err < 0)
		perror("bind() failed in init");
	err = listen(s, SOMAXCONN);
	if (err < 0)
		perror("listen() failed in init");
	pollfd add;
	add.fd = s;
	add.events = POLLIN;
	add.revents = 0;
	m.push_back(add);//push_back the full pollfd struct
	return (0);
}

string	webserv::pg_tst()
{
	std::ostringstream oss;
	oss << "HTTP/1.1 200 OK\r\n";
	oss << "Cache-Control: no-cache, private\r\n";
	oss << "Content-Type: text/html\r\n";
	oss << "Content-Length: 20\r\n";
	oss << "\r\n";
	oss << "<h1>mamamiiiiia<h1>";
	string mama = oss.str();
	return (mama);
	// 
}

int webserv::run()
{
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
		int fds = m.size();
		for (int i = 0; i < fds; i++)
		{
			if (m[i].revents == 0)
				continue ;
			if (m[i].revents != POLLIN)
			{
				cout << "revents failed in run" << endl;
				running = false;
				break ;
			}
			if (m[i].fd == s)//new connection
			{
				cout << m[i].fd << " = " << s << endl;
				int ns = 1;
				//while (ns >= 0)
				//{
					ns = accept(s, res->ai_addr, &res->ai_addrlen);
					if (ns < 0)
					{
						cout << "Invalid connection" << endl;
						break ;
					}
					pollfd add;
					add.fd = ns;
					add.events = POLLIN;
					add.revents = 0;
					m.push_back(add);
					fds++;
					cout << "new connection added successfully -> " << ns << "-" << m.size() << endl;
				//}
			}
			else
			{
				char buffer[4096];
				int len = recv(m[i].fd, buffer, 4096, 0);
				buffer[len] = '\0';
				if (len < 0)
				{
					cout << "error" << endl;
					return (1);//temporary
				}
				else if (len == 0)
				{
					cout << "Disconnect" << endl;
					return (freeaddrinfo(res), close(s), close(m[i].fd),  0);//tmp
				}
				else
				{
					cout << buffer << endl;
					string msg = pg_tst();
					int bs = send(m[i].fd, msg.c_str(), msg.size() + 1, 0);
					cout << bs << " " << msg.size() << endl;
					if (bs < (int)msg.size())
						cout << "Issue with send" << endl;
				}
			}
		}
	}
	close(s);//close all fds pls
	freeaddrinfo(res);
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