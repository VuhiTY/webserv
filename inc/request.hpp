#pragma once

#include "include.h"
#include "webconfig.hpp"

class Request
{
	private:
		string _method;
		string _path;
		string _HTTPVersion;

		map<string, string>	_headers;
		map<string, string>	_cookies;
		string				_body;

		bool				_isComplete;
		bool				_chunked;
		string				_toSend;
		size_t				_sentSize;
		string				_buff;
		int					_code;

		size_t				_headerEnd;

		pollfd _sock;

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
		string& getToSend();
		size_t getSentSize();
		size_t getHeaderEnd();
		string& getBuff();
		pollfd& getSock();
		int getCode();
		bool isChunk();

		// setters
		void setToSend(string);
		void sizeSent(int);
		void setCode(int);
		void foundChunk();
		void setHeaderEnd(size_t);
	
		// member functions
		int printRequest();
		int isvalid() const;
		bool isComplete();
		void complete();
		void HTTParse();
		// int handleGET();
		// int	handlePOST();
		// int	handlePOSTlogin(string filename);
		// int	handlePOSTsignup(string filename);
		// int handleDELETE();
		// int handleLOGIN();
		// int	handlePOSTsignup();
		pid_t execPy(int, string&);

		// constructors
		Request();
		Request(pollfd sock);
};
