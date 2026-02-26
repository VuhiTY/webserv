#pragma once

#include "include.h"

class Request
{
	private:
		string _method;
		string _path;
		string _HTTPVersion;
		map<string, string> _headers;
		map<string, string> _cookies;
		string _body;

		string	_HTTParseElement(const char*& buf);
		void _cookieParse();
		void 	_addHeader(string header);

	public:
		// getters
		string getMethod();
		string getPath();
		string getHTTPVersion();
		map<string, string> getHeaders();
		map<string, string> getCookies();
		string getBody();

		// member functions
		int printRequest();
		int handleGET();
		int	handlePOST_test_help();
		int handleDELETE();
		// int handleLOGIN();
		void execPy(int socket, string path);

		// constructors
		Request();
		Request(const char* buf);
};
