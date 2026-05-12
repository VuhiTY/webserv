#pragma once

#include "include.h"
#include "webconfig.hpp"
#include "minireq.hpp"

// #define MAX_IN_MEMORY 10 * 1024 * 1024

class Request
{
	private:

		// Base info
		bool				_disk;
		pollfd 				_sock;
		string				_method;
		string				_path;
		string				_lastpath;

		string				_HTTPVersion;
		string				_buff;
		bool				_red;
		int					_code;

		// Request - Header
		size_t				_headerEnd;
		string				_fullheader;
		map<string, string>	_headers;
		map<string, string>	_cookies;
		// Request - Body
		// static const size_t MAX_IN_MEMORY = 10 * 1024 * 1024;
		// static const size_t MAX_IN_PIPE = 65535;
		static const size_t MAX_IN_MEMORY = 65535;
		int 				_mode;
		bool				_end, _multiparse, _multiparseend;
		string				_hex, bdend, tocmp, zo, boundary;
		size_t				_lastChunkSaid;
		size_t				_bodySize;
		size_t				_curBodySize;// only works with non chunk, name misleading
		string				_body;
		vector<Minireq>		_mnreq;
		string				_idin;
		int					_fdin;
		string				_idout;
		int					_fdout;
		// Status values
		bool				_chunked;
		bool				_multipart;
		bool				_cgiComplete;
		bool				_isComplete;
		// Sendback
		string				_toSend;
		size_t				_sentSize;

		string	_HTTParseElement(const char*& buf);
		void	_cookieParse();
		void 	_addHeader(string header);

	public:

		vector<string>		_cookie;
		string				_sessionId;
		string				_location;
		string				_redirect;
		string				_dir;
		ConfigC				_settings;
		int					_retbody;
		bool				_block;
		size_t				_payload;// from size to 0, triggers 413 and _block
		int					_inout[2];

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
		string	getLastPath();
		string& getBuff();
		pollfd& getSock();
		int		getRed();
		int 	getCode();
		int 	getFd();
		int 	getFdin();
		int 	getFdout();
		string&	getIdin();
		string&	getIdout();
		bool	getDisk();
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
		void setDisk(bool d);
	
		// member functions
		void killtmp();
		int printRequest();
		int isvalid() const;
		int	handlePATH_cutting(map<string, ConfigC> location);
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
		// Request();
		Request(pollfd, bool);
		~Request();
};
