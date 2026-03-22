
#pragma once

#include "fileInfos.hpp"
#include "include.h"
#include "request.hpp"
#include "session.hpp"
#include "user.hpp"
#include "webconfig.hpp"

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
		vector<User>			_usr;
		vector<string>			_cookie;
		string					redirect;
		string					sessionId;

		int isock;

		int 	handleRequests(Request);

	public:

		webserv(ConfigC);
		~webserv();

		// Base
		int		init(string); //port
		int		run_error_handling(short ev);
		int		run();
		int		onConnect(int &); //listening socket
		int		onDisconnect(); //int is client index
		int		onReceive();
		int		onSend(string, int);
		int		onSendErr(string c, int);
		int 	onSend(string file, string c, int);
		// Request Handling
		int		handleGET(Request);
		int		handlePOST(Request);
		int		switch_theme(map<string, string>);
		int		handleLOGIN(string);
		int		handleSIGNUP(string filename, string path, string b);
		int		handleSIGNOUT(string filename);
		int		handleDELETE(Request);

		vector<Request> getRequest();

		User*	session_user_exist();
		string	headerMaker(string c, string x, size_t l);
		string	headerMaker(string file, string c, string x, size_t l);
		string	headerMaker(string code, size_t l);
		string	listing(string path, vector<fileInfos> fi);
		void	html_template(string &content);
		void	check_default();

		vector<fileInfos>	fileInfosFinder(string);

		class ExInvalidConfig : public std::exception { public :
		const char *what() const throw()
		{ return ("Error: config file is incompatible"); } };
};
