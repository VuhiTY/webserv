
#pragma once
/*#ifndef __WEBSERV_HPP__
#define __WEBSERV_HPP__*/

#include <vector>
#include <cerrno>
#include <poll.h>
#include <stdio.h>
#include <netdb.h>
#include <fcntl.h>
#include <cstring>
#include <signal.h>
#include <dirent.h>
#include <unistd.h>
#include <iostream>
#include <sys/wait.h>
#include <sys/stat.h>
#include <arpa/inet.h>
#include <sys/types.h>
#include <sys/epoll.h>
#include <sys/socket.h>
#include <sys/select.h>
// #include <sys/event.h> // ?????

using std::cout;
using std::cerr;
using std::endl;
using std::string;
using std::vector;

class webserv
{
	private:

		const string	ipa;
		string			p;
		int				s;
		vector<pollfd>	m;//needs to be an array but but :(
		addrinfo		hints;
		addrinfo		*res;//for the free really

	public:

		webserv(const string, string);
		~webserv();
		//virtual method init()
		int		init();
		//virtual method run()
		int		run();
		//virtual method send()
		//virtual method receive()
		//virtual method connect()
		//virtual method disconnect()
};

//#endif