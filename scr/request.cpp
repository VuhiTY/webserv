#include "request.hpp"

// ------------- MEMBER FUNCTIONS -------------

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

	if (header == "EOF")
		return;

	int i = 0;
	while (header[i] && header[i] != ':')
	{
		s1 += header[i];
		i++;
	}

	if (!s1.back())
		throw std::invalid_argument("wtf??");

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
