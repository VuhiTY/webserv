#pragma once

#include "include.h"
#include "webconfig.hpp"

class Request
{
	private:
		string _method;
		string _path;
		string _HTTPVersion;

		map<string, string> _headers;
		map<string, string> _cookies;
		string _body;

		bool _isComplete;
		string _toSend;
		int _sentSize;

		pollfd& sock;

		string	_HTTParseElement(const char*& buf);
		void	_cookieParse();
		void 	_addHeader(string header);

	public:
		// getters
		const string& getMethod();
		const string& getPath();
		const string& getHTTPVersion();
		const map<string, string>& getHeaders();
		const map<string, string>& getCookies();
		const string& getBody();

		// member functions
		int printRequest();
		int isvalid() const;
		// int handleGET();
		// int	handlePOST();
		// int	handlePOSTlogin(string filename);
		// int	handlePOSTsignup(string filename);
		// int handleDELETE();
		// int handleLOGIN();
		// int	handlePOSTsignup();
		pid_t execPy(int socket, string path);

		// constructors
		Request();
		Request(const char* buf);
};
