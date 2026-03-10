#include "request.hpp"

// ------------- MEMBER FUNCTIONS -------------

int Request::printRequest()
{
	std::cout << "Method, path, version: " << _method << ", " << _path << ", " << _HTTPVersion << endl;

	map<string, string>::iterator it = _headers.begin();
	while (it != _headers.end())
	{
		cout << it->first << ": " << it->second << endl;
		it++;
	}
	cout << _body << endl;
	return 0;
}

string Request::_HTTParseElement(const char*& buf)
{
	string element;

	// calls for headers
	if (*buf == '\n')
	{
		buf++;
		if (!*buf || *buf == '\n')
			return ("EOF");

		// there should be a new header to add
		while (*buf && *buf != '\n')
		{
			element += *buf;
			buf++;
		}
		return (element);
	}

	// calls for the first line of the request
	while (*buf && *buf != ' ' && *buf != '\n')
	{
		element += *buf;
		buf++;
	}
	if (*buf != '\n')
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
	
	while (header[i] && header[i] != '\n')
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

	for (int i = 0; cookies[i]; i++)
	{
		while (std::isspace(cookies[i]))
			i++;

		while (cookies[i] && cookies[i] != '=')
		{
			key += cookies[i];
			i++;
		}
		if (cookies[i] && cookies[i] == '=' && cookies[i + 1])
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
}

/// GETTERS
string Request::getMethod()
{
	return _method;
}

string Request::getPath()
{
	return _path;
}

string Request::getHTTPVersion()
{
	return _HTTPVersion;
}

map<string, string> Request::getHeaders()
{
	return _headers;
}

map<string, string> Request::getCookies()
{
	return _cookies;
}

string Request::getBody()
{
	return _body;
}

// ------------- CONSTRUCTORS & DESTRUCTORS ------------

Request::Request() {}

Request::Request(const char* buf)
{
	// cout << "helloo request " << endl;
	// first call returns method
	_method = _HTTParseElement(buf);

	// second call returns path
	_path = _HTTParseElement(buf);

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
		if (!buf[1] || std::isspace(buf[1]))
			break;
		_addHeader(_HTTParseElement(buf));
	}

	// rest of the buffer is thrown into _body
	if (*buf && _method == "POST")
	{
		buf++;
		_body = buf;
	}

	_cookieParse();
}
