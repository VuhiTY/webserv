
#pragma once

#include "fileInfos.hpp"
#include "include.h"
#include "request.hpp"
#include "session.hpp"
#include "user.hpp"
#include "webconfig.hpp"
#include "cgi.hpp"

#define FD_TIMEOUT 60 // in seconds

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
		string					_dir;
		vector<cgi>				_cgi;
		string					redirect;
		string					sessionId;
		string					_location; // Pathrick my beloved...
		string					indexFile;
		map<int, time_t>		_timeout;
		ConfigC					_settings;

		int isock;

		int 	handleRequests(Request&);
		int		handleRequestsCgi(Request& req);
		int		handleRequestsCode(Request& req, int retbody);
		int		cgiRead(Request& req, string& c);
		string 	contentGen(string, int, Request&);
		void	timeout();

	public:

		webserv(ConfigC);
		~webserv();

		// Base
		int		init(string); //port
		int		run_error_handling(short ev);
		int		run_execution();
		int		run();
		int		onConnect(int &); //listening socket
		int		onDisconnect(); //int is client index
		int		onReceive(Request&);
		int		onSendErr(int, Request&);
		int 	onSend(string, int, Request&);
		// Request Handling
		int		handlePATH(Request&, int&);
		int		handlePATH_cutting(map<string, ConfigC>, string&, string&);
		int		handleMETHOD(string, string);// Throws exception on fail
		int		handleMETHOD(string, ConfigC);// Throws exception on fail
		int 	executeMETHOD(Request&, string, string&, bool);
		int		handleGET(int);
		int		handlePOST(Request&, string&);
		//int 	handlePOSTmultipart(string, string, string&);
		int 	handlePOSTwrite(string, string, bool, string, string&);
		//int	handlePOSTwrite(Minireq&, string&);
		int		handleDELETE();
		int		switch_theme(map<string, string>);
		int		handleLOGIN(string);
		int		handleLOGOUT(Request&);
		int		handleSIGNUP(string filename, string path, string b);
		int		handleSIGNOUT(Request& req);
		int		cgiCheck();
		vector<Request> getRequest();
		// Utils
		string		getSp();
		Session*	session_exist();
		User*		session_user_exist();
		string		headerMaker(string, size_t, Request&);
		string		listing(string path);
		void		html_template(string &content, Request&);
		// Configs
		void		check_default(ConfigC&);
		void		check_default_local(ConfigC&);
		void		config_override(ConfigC&, ConfigC&);

		map<string, fileInfos>	fileInfosFinder(string);

		class ExInvalidConfig : public std::exception { public :
		const char *what() const throw()
		{ return ("Error: config file is incompatible"); } };
		class ExCgi : public std::exception { public :
		const char *what() const throw()
		{ return ("Error: invalid read on cgi"); } };
};
