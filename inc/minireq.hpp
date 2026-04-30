#pragma once

#include "include.h"

class Minireq
{
	private:

		string				_id;
		bool				_state;
		bool				_header;
		bool				_mode;
		map<string, string>	_headers;
		string				_filename;
		string				_ext;
		string				_body;
		string				_zo;
		string				_tt;
		string				_key;
		size_t				_mem;
		size_t				_bodysize;
		int					_fd;

		bool				_disk;
		static const size_t MAX_IN_MEMORY = 10 * 1024 * 1024;

	public:

		// getters
		map<string, string> getHeaders() const;
		string&				getBody();
		bool				getState() const;
		string				getFilename() const;
		string				getExt() const;
		string				getId() const;
		size_t				size() const;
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
		Minireq(string, bool);
		Minireq(const Minireq&);
		~Minireq();

		// overload
		Minireq& 			operator=(const Minireq&);
};
