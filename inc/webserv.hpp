
#pragma once

#include "fileInfos.hpp"
#include "include.h"
#include "request.hpp"
#include "session.hpp"
#include "user.hpp"
#include "webconfig.hpp"
#include "cgi.hpp"

#define FD_TIMEOUT 5 // in seconds

class webserv
{
	private:

		ConfigC					c; //config

		const string			ipa;
		vector<string>			pl; //port list
		vector<int>				sl; //listener socket(s) list
		vector<pollfd>			m; //list of sockets - master
		// vector<int>				mi; //list of sockets - master -> points to index of their sl and pl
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

		int isock;

		int 	handleRequests(Request&);
		string	contentGenErr(string filename, string c, int h, Request req);
		string 	contentGen(string, string, int, Request);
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
		// int		onSend(string, int);
		int		onSendErr(string c, int, Request&);
		int 	onSend(string file, string c, int, Request&);
		// Request Handling
		int		handlePATH(Request);
		int		handleMETHOD(string, string);// Throws exception on fail
		int		handleMETHOD(string, ConfigC);// Throws exception on fail
		int		handleGET(string, string);
		int		handlePOST(Request, bool);
		int		handleDELETE(string);
		int		switch_theme(map<string, string>);
		int		handleLOGIN(string);
		int		handleLOGOUT(Request);
		int		handleSIGNUP(string filename, string path, string b);
		int		handleSIGNOUT(Request req);
		// int		handleSIGNOUT(string filename);
		int		cgiCheck();
		vector<Request> getRequest();

		string		getSp();
		Session*	session_exist();
		User*		session_user_exist();
		string		headerMaker(string, string, string, size_t, Request);
		// string		headerMaker(string code, size_t l);
		string		pathing(string path, string name, bool dih);
		string		listing(string path);
		void		html_template(string &content, Request);
		void		check_default(ConfigC&);
		void		check_default_local(ConfigC&);
		void		config_override(ConfigC&, ConfigC&);

		/*string	desencodeming(string s);
		string	encodeming(string s);
		int		chckName(string s);*/
		vector<fileInfos>	fileInfosFinder(string);

		class ExInvalidConfig : public std::exception { public :
		const char *what() const throw()
		{ return ("Error: config file is incompatible"); } };
};
