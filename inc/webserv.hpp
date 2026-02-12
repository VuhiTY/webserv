
#pragma once

#include "include.h"
#include "webconfig.hpp"
#include "request.hpp"

class webserv
{
	private:

		ConfigC					c; //config

		const string			ipa;
		vector<string>			pl; //port list
		vector<int>				sl; //listener socket(s) list
		vector<pollfd>			m; //list of sockets - master
		addrinfo				hints; //config
		map<string, addrinfo *>	res; //port - adress
		vector<Request>			_req;


		string	HTTParseElement(const char*& buf);

		int 	handleRequests(int&);
		int		handleGET(int&);
		int		handlePOST_test_help(int&);
		int 	handleDELETE(int&);
		int		execPy(int&, string path);

	public:

		webserv(ConfigC);
		~webserv();

		int		init(string); //port
		int		run();
		int		onConnect(int &); //listening socket
		int		onDisconnect(int &); //int is client index
		int		onReceive(int &);
		int		onSend(int &);
		int 	onSend(int& i, string file);

		vector<Request> getRequest();

		void HTTParse(const char *buffer);

		class ExInvalidConfig : public std::exception { public :
		const char *what() const throw()
		{ return ("Error: config file is incompatible"); } };
};
