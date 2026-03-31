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

// ------------- CONSTRUCTORS & DESTRUCTORS ------------

Request::Request() {}

Request::Request(const char* ptr, size_t buf_size)
{
	const char* buf = ptr;
	// first call returns method
	_method = _HTTParseElement(buf);

	// second call returns path
	_path = percentDecoder(_HTTParseElement(buf));

	// adjusting path
	string path = _path;
	while (static_cast<int>(path.find("%20")) != -1)
		path.replace(path.find("%20"), 3, " ");
	_path = "." + path;

	// third call returns HTTP version
	_HTTPVersion = _HTTParseElement(buf);

	// subsequent calls until newline return headers
	if (!*buf)
		return;
	_addHeader(_HTTParseElement(buf));

	while (*buf)
	{
		if (!buf[1] || !buf[2] || std::isspace(buf[2]))
			break;
		_addHeader(_HTTParseElement(buf));
	}

	if (buf - ptr > 4)
	{
		buf += 4;// skips "\r\n\r\n"
		size_t i = buf - ptr;
		// rest of the buffer is thrown into _body
		string nb(buf, buf_size - i);
		_body.assign(nb);
	}

	_cookieParse();
}
