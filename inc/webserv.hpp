
#pragma once

#include "include.h"
#include "webconfig.hpp"
#include "request.hpp"
#include "session.hpp"
#include "user.hpp"

class webserv
{
	private:

		ConfigC					c; //config

		const string			ipa;
		vector<string>			pl; //port list
		vector<int>				sl; //listener socket(s) list
		vector<pollfd>			m; //list of sockets - master
		addrinfo				hints; //config
		map<string, addrinfo *>	res; //port - address
		ConfigC					codes; //code - message
		vector<Request>			_req;
		vector<Session>			_ses;

		int isock;

		int 	handleRequests(Request);

	public:

		webserv(ConfigC);
		~webserv();

		int		init(string); //port
		int		run_error_handling(short ev);
		int		run();
		int		onConnect(int &); //listening socket
		int		onDisconnect(); //int is client index
		int		onReceive();
		// int		onSend();
		// int		onSend(string);
		int		onSend(string, int);
		// int 	onSend(string file);
		// int 	onSendHEAD(string file, string c);
		// int 	onSendHEAD(string co);
		// int 	onSend_tst(string file, string c);
		int 	onSend(string file, string c, int);
		// int		onSendErr(string c);
		int		onSendErr(string c, int);

		vector<Request> getRequest();

		string	headerMaker(string c, string x, size_t l);
		string	headerMaker(string code, size_t l);
		void	check_default();

		class ExInvalidConfig : public std::exception { public :
		const char *what() const throw()
		{ return ("Error: config file is incompatible"); } };
};
