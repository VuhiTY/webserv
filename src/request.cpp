#include "request.hpp"

// ------------- MEMBER FUNCTIONS -------------

int Request::printRequest()
{
	cout << "Method, path, version: " << _method << ", " << _path << ", " << _HTTPVersion << endl;

	map<string, string>::iterator it = _headers.begin();
	while (it != _headers.end())
	{
		cout << it->first << ": " << it->second << endl;
		it++;
	}
	return 0;
}

int Request::isvalid() const
{
	// checking method
	/*if (_method.empty())
		return 400;

	if (methods.empty())
		return 405;
	int i = 0;
	while (methods[i].getStr() != methods.back().getStr())
	{
		if (_method == methods[i].getStr())
			break;
		i++;
	}
	if (_method != methods[i].getStr())
		return 405;*/

	//checking path
	if (_path.empty())
		return 400;

	// checking version
	if (_HTTPVersion != "HTTP/1.1")
		return 400;

	return 0;
}

void Request::complete()
{
	_isComplete = true;
}

void Request::HTTParse()
{
	const char* buf = _buff.c_str();
	const char* ptr = _buff.c_str();
	size_t buf_size = _buff.size();
	// first call returns method
	_method = _HTTParseElement(buf);

	// second call returns path
	_path = percentDecoder(_HTTParseElement(buf));
	_path = "." + _path;

	// third call returns HTTP version
	_HTTPVersion = _HTTParseElement(buf);

	// subsequent calls until newline return headers
	if (!*buf)
		return ;
	_addHeader(_HTTParseElement(buf));

	while (*buf)
	{
		if (!buf[1] || !buf[2] || std::isspace(buf[2]))
			break;
		_addHeader(_HTTParseElement(buf));
	}

	// rest of the buffer is thrown into _body
	/*if (*buf && _method == "POST")
	{
		if (std::strlen(buf) >= 4)
		{
			buf += 4;
			_body = buf;
		}
		else
			_body = '\0';
	}*/
	/*if (ptr - buf > 4)
	{
		ptr += 4;// skips "\r\n\r\n"
		size_t i = ptr - buf;
		// rest of the buffer is thrown into _body
		string nb(ptr, buf_size - i);
		_body.assign(nb);
	}*/
	if (buf - ptr > 4)
	{
		cout << buf << endl;
		buf += 4;// skips "\r\n\r\n"
		if (isChunk())
		{
			std::stringstream ss;
			while (*buf)
			{
				int chunk;
				while (isHex(*buf))
				{
					ss << *buf;
					buf++;
				}
				ss >> std::hex >> chunk;
				if (chunk == 0)
					break;
				buf += 2;
				for (int i = 0; i < chunk && buf[i] != '\r' && buf[i + 1] != '\n'; i++)
				{
					_buff += *buf;
					buf++;
				}
				buf += 2;
			}
		}
		else
		{
			size_t i = buf - ptr;
			// rest of the buffer is thrown into _body
			string nb(buf, buf_size - i);
			_body.assign(nb);
		}
	}

	_cookieParse();
}

string Request::_HTTParseElement(const char*& buf)
{
	string element;

	// calls for headers
	if (*buf == '\r' && *(buf + 1) == '\n')
	{
		buf += 2;
		// there should be a new header to add
		while (*buf && (*buf != '\r' && *(buf + 1) != '\n'))
		{
			element += *buf;
			buf++;
		}
		return (element);
	}

	// calls for the first line of the request
	while (*buf && *buf != ' ' && (*buf != '\r' && *(buf + 1) != '\n'))
	{
		element += *buf;
		buf++;
	}
	if (*buf && *buf != '\r' && *(buf + 1) != '\n')
		buf++;
	return (element);
}

void Request::_addHeader(string header)
{
	string s1;
	string s2;

	if (header == "EOF" || !header[0])
		return;

	int i = 0;
	while (header[i] && header[i] != ':')
	{
		s1 += header[i];
		i++;
	}

	i++;
	while (header[i] && isspace(header[i]))
		i++;

	while (header[i] && (header[i] != '\r' && header[i + 1] != '\n'))
	{
		s2 += header[i];
		i++;
	}

	_headers[s1] = s2;
}

void Request::_cookieParse()
{
	_cookies.clear();
	// checking if there is an active "Cookie" header
	map<string, string>::iterator it = _headers.find("Cookie");
	if (it == _headers.end())
		return ;

	// actually parsing cookies
	string cookies = _headers["Cookie"];
	string key;
	string val;

	for (size_t i = 0; i < cookies.size(); i++)
	{
		while (std::isspace(cookies[i]))
			i++;

		while (cookies[i] && cookies[i] != '=')
		{
			key += cookies[i];
			i++;
		}
		if (cookies[i] && cookies[i] == '=' && i < (cookies.size() - 1))
		{
			i++;
			while (cookies[i] && cookies[i] != ';' && cookies[i] != '\r' && cookies[i + 1] != ' ')
			{
				val += cookies[i];
				i++;
			}
		}
		if (!key.empty() && !val.empty())
			_cookies[key] = val;
		key.clear();
		val.clear();
	}
	// for (int i = 0; cookies[i]; i++)
	// {
	// 	while (std::isspace(cookies[i]))
	// 		i++;

	// 	while (cookies[i] && cookies[i] != '=')
	// 	{
	// 		key += cookies[i];
	// 		i++;
	// 	}
	// 	if (cookies[i] && cookies[i] == '=' && cookies[i + 1])
	// 	{
	// 		i++;
	// 		while (cookies[i] && cookies[i] != ';' && cookies[i] != '\r' && cookies[i + 1] != ' ')
	// 		{
	// 			val += cookies[i];
	// 			i++;
	// 		}
	// 	}
	// 	if (!key.empty() && !val.empty())
	// 		_cookies[key] = val;
	// 	key.clear();
	// 	val.clear();
	// } // i keep this just in case but hum bye bye
}

/// GETTERS
const string& Request::getMethod()
{
	return _method;
}

const string& Request::getPath()
{
	return _path;
}

const string& Request::getHTTPVersion()
{
	return _HTTPVersion;
}

const map<string, string>& Request::getHeaders()
{
	return _headers;
}

const map<string, string>& Request::getCookies()
{
	return _cookies;
}

const string& Request::getBody()
{
	return _body;
}

pollfd& Request::getSock()
{
	return _sock;
}

string& Request::getBuff()
{
	return _buff;
}

string& Request::getToSend()
{
	return _toSend;
}

size_t Request::getSentSize()
{
	return _sentSize;
}

bool Request::isComplete()
{
	return _isComplete;
}

bool Request::isChunk()
{
	return _chunked;
}

int Request::getCode()
{
	return _code;
}

void Request::setToSend(string str)
{
	_toSend = str;
}

void Request::sizeSent(int size)
{
	_sentSize += size;
}

void Request::setCode(int code)
{
	_code = code;
}

void Request::foundChunk()
{
	_chunked = true;
}

// ------------- CONSTRUCTORS & DESTRUCTORS ------------

// Request::Request() {}

Request::Request(pollfd sock)
	: _isComplete(false), _sentSize(0), _code(0), _sock(sock) {}
