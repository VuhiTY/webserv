#include "minireq.hpp"

Minireq::Minireq(string b) : _boundary(b){}
Minireq::Minireq(const Minireq& m) : _headers(m._headers), _boundary(m._boundary), _body(m._body), _toCmp(m._toCmp), _key(m._key), _fd(m._fd){}
Minireq::~Minireq(){}
Minireq& Minireq::operator=(const Minireq& m)
{
	if (this != &m)
	{
		_headers = m._headers;
		_boundary = m._boundary;
		_body = m._body;
		_toCmp = m._toCmp;
		_key = m._fd;
		_fd = m._fd;
	}
	return (*this);
}

map<string, string> Minireq::getHeaders() const
{
	return (_headers);
}

string	Minireq::getBoundary() const
{
	return (_boundary);
}

string	Minireq::getBody() const
{
	return (_body);
}

string	Minireq::getToCmp() const
{
	return (_toCmp);
}

string	Minireq::getKey() const
{
	return (_key);
}

int	Minireq::getFd() const
{
	return (_fd);
}

void	Minireq::setHeaders(const map<string, string>& h)
{
	_headers = h;
}

void	Minireq::setBoundary(const string& b)
{
	_boundary = b;
}

void	Minireq::setBody(const string& b)
{
	_body = b;
}

void	Minireq::setToCmp(const string& tc)
{
	_toCmp = tc;
}

void	Minireq::setKey(const string& k)
{
	_key = k;
}

void	Minireq::setFd(const int& fd)
{
	_fd = fd;
}
