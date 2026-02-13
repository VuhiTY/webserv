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
	return 0;
}

string Request::HTTParseElement(const char*& buf)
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

string Request::getBody()
{
	return _body;
}

/// SETTERS
void Request::setMethod(string method)
{
	_method = method;
}

void Request::setPath(string path)
{
	_path = path;
}

void Request::setHTTPVersion(string version)
{
	_HTTPVersion = version;
}

void Request::addHeader(string header)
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

// ------------- CONSTRUCTORS & DESTRUCTORS ------------

Request::Request() {}

Request::Request(const char* buf)
{
	// cout << "helloo request " << endl;
	// first call returns method
	_method = HTTParseElement(buf);

	// second call returns path
	_path = HTTParseElement(buf);

	// adjusting path
	string path = _path;
	while (static_cast<int>(path.find("%20")) != -1)
		path.replace(path.find("%20"), 3, " ");
	_path = "." + path;

	// third call returns HTTP version
	_HTTPVersion = HTTParseElement(buf);

	// subsequent calls until newline return headers
	if (!*buf)
		return;
	addHeader(HTTParseElement(buf));

	while (*buf)
	{
		if (!buf[1] || std::isspace(buf[1]))
			break;
		addHeader(HTTParseElement(buf));
	}
	_body.clear();
	if (*buf && _method == "POST")
	{
		buf++;
		_body = buf;
	}
}
