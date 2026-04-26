#pragma once

#include "include.h"

class Minireq
{
	private:

		bool				_state;
		bool				_header;
		bool				_mode;
		map<string, string>	_headers;
		string				_id;
		string				_body;
		string				_zo;
		string				_tt;
		string				_key;
		size_t				_mem;
		int					_fd;

	public:

		// getters
		map<string, string> getHeaders() const;
		string&				getBody();
		bool				getState() const;
		string				getKey() const;
		int					getFd() const;

		// setters
		void				setHeaders(const map<string, string>&);		
		void				setBody(const string&);
		void				setKey(const string&);
		void				setFd(const int&);
	
		// members
		int					miniparse(char);
		void				append(char);

		// constructors
		Minireq();
		Minireq(const Minireq&);
		~Minireq();

		// overload
		Minireq& 			operator=(const Minireq&);
};
