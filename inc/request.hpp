#pragma once

#include "include.h"

class Request
{
	private:
		string _method;
		string _path;
		string _HTTPVersion;
		map<string, string> _headers;
		string _body;

		int fd;

		string	HTTParseElement(const char*& buf);
//
	public:
		// getters
		string getMethod();
		string getPath();
		string getHTTPVersion();
		map<string, string> getHeaders();
		string getBody();

		// member functions
		int printRequest();
		//int handleRequests(Request);
		int handleGET();
		int	handlePOST();
		int	handlePOSTlogin(string filename);
		int	handlePOSTsignup(string filename);
		int handleDELETE();
		int	handlePOSTsignup();
		void execPy(int socket, string path);

		// setters, you might not want to use these
		void 	setMethod(string method);
		void 	setPath(string path);
		void 	setHTTPVersion(string version);
		void 	addHeader(string header);

		// constructors
		Request();
		Request(const char* buf);
};
