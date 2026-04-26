#pragma once

#include "include.h"

class Minireq
{
	private:

		map<string, string>	_headers;
		string				_boundary;
		string				_body;
		string				_toCmp;
		string				_key;
		int					_fd;

	public:

		// getters
		map<string, string> getHeaders() const;
		string				getBoundary() const;
		string				getBody() const;
		string				getToCmp() const;
		string				getKey() const;
		int					getFd() const;

		// setters
		void				setHeaders(const map<string, string>&);		
		void				setBoundary(const string&);
		void				setBody(const string&);
		void				setToCmp(const string&);
		void				setKey(const string&);
		void				setFd(const int&);
	

		// constructors
		Minireq(string);
		Minireq(const Minireq&);
		~Minireq();

		// overload
		Minireq& 			operator=(const Minireq&);
};
