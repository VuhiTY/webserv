#pragma once

#include "include.h"
#include "webconfig.hpp"
#include "minireq.hpp"

// #define MAX_IN_MEMORY 10 * 1024 * 1024

class Request
{
	private:
		string				_method;
		string				_path;
		string				_HTTPVersion;

		map<string, string>	_headers;
		map<string, string>	_cookies;
		string				_body;

		bool				_isComplete;
		bool				_chunked;
		bool				_multipart;
		bool				_cgiComplete;
		string				_toSend;
		size_t				_sentSize;
		string				_buff;
		int					_code;

		size_t				_headerEnd;
		size_t				_curBodySize;
		size_t				_bodySize;
		string				_fullheader;
		string				_idin;
		string				_idout;
		pollfd 				_sock;
		vector<Minireq>		_mnreq;

		int					_fdin;
		int					_fdout;
		bool				_disk;
		static const size_t MAX_IN_MEMORY = 10 * 1024 * 1024;

		string	_HTTParseElement(const char*& buf);
		void	_cookieParse();
		void 	_addHeader(string header);

	public:
		//quick use chunk tracker
		bool _end;
		int _mode;
		string 				_hex;
		size_t				_lastChunkSaid;

		//quick use miniparse

		int header;
		int mode;
		map<string, string> headers;
		string key;
		string zo;//zero, one
		string tt;//two, three

		bool multipar;
		bool multiparseend;
		string towrite;
		string bdend, tocmp;
		string boundary, boundary_end;

		// getters
		const string& getMethod();
		const string& getPath();
		const string& getHTTPVersion();
		const map<string, string>& getHeaders();
		const map<string, string>& getCookies();
		const string& getBody();
		vector<Minireq>& getMinireq();
		string& getToSend();
		size_t	getSentSize();
		size_t	getHeaderEnd();
		size_t	getBodySize();
		size_t	getCurBodySize();
		string& getBuff();
		pollfd& getSock();
		int 	getCode();
		int 	getFd();
		int 	getFdin();
		int 	getFdout();
		string&	getIdin();
		string&	getIdout();
		bool	isChunk();
		bool	isMultipart();
		bool	isCgiComplete();
		// setters
		void setToSend(string);
		void sizeSent(int);
		void setCode(int);
		void setFdout(int fd);
		void setCgiComplete(bool cc);
		void foundChunk();
		void setHeaderEnd(size_t);
	
		// member functions
		void killtmp();
		int printRequest();
		int isvalid() const;
		bool isComplete();
		void complete();
		void HTTParse();
		void append(char);
		void append(string , size_t, size_t);
		//void	parseContentLengthBody(const char* buf, size_t size);
		//void	parseChunkedBody(const char* buf, size_t size);
		//int miniparse(char c);
		int multiparse(char c);
		int parseChunked();
		// int handleGET();
		// int	handlePOST();
		// int	handlePOSTlogin(string filename);
		// int	handlePOSTsignup(string filename);
		// int handleDELETE();
		// int handleLOGIN();
		// int	handlePOSTsignup();
		pid_t execPy(int, string&, string);
		char **envpmaker(string, bool);

		// constructors
		Request();
		Request(pollfd sock, bool);
		~Request();
};
