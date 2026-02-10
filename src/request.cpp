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
