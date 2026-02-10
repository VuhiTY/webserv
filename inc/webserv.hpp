
#pragma once
/*#ifndef __WEBSERV_HPP__
#define __WEBSERV_HPP__*/

#include "webconfig.hpp"

#include <map>
#include <vector>
#include <cerrno>
#include <poll.h>
#include <stdio.h>
#include <netdb.h>
#include <fcntl.h>
#include <cstring>
#include <string>
#include <fstream>
#include <sstream>
#include <iostream>
#include <signal.h>
#include <dirent.h>
#include <unistd.h>
#include <exception>
#include <sys/poll.h>
#include <sys/wait.h>
#include <sys/stat.h>
#include <arpa/inet.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/select.h>
// #include <sys/event.h> // ?????

using std::map;
using std::cout;
using std::cerr;
using std::endl;
using std::string;
using std::vector;
using std::exception;
using std::ostringstream;

class webserv
{
	private:

		ConfigC					c;//config

		const string			ipa;
		vector<string>			pl; //port list
		vector<int>				sl; //listener socket(s) list
		vector<pollfd>			m; //list of sockets - master
		addrinfo				hints; //config
		map<string, addrinfo *>	res; //port - adress

	public:

		webserv(ConfigC);
		~webserv();

		int		init(string); //port
		int		run();
		int		onConnect(int &); //listening socket
		int		onDisconnect(int &); //int is client index
		int		onReceive(int &);
		int		onSend(int &);

		class ExInvalidConfig : public std::exception { public :
		const char *what() const throw()
		{ return ("Error: config file is incompatible"); } };
};

//#endif