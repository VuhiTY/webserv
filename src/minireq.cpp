#include "minireq.hpp"

Minireq::Minireq() : _state(0), _header(0), _mode(0), _mem(0), _fd(-1)
{
	/*string file = "Data/database/sus.png";
    _fd = open(file.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);*/
}
Minireq::Minireq(const Minireq& m) : _state(m._state), _header(m._header), _mode(m._mode), _headers(m._headers), _id(m._id), _body(m._body), _zo(m._zo), _tt(m._tt), _key(m._key), _mem(m._mem), _fd(m._fd) {}
Minireq::~Minireq()
{
	if (_fd > 1)
		close(_fd);
}
Minireq& Minireq::operator=(const Minireq& m)
{
	if (this != &m)
	{
		_state = m._state;
		_header = m._header;
		_mode = m._mode;
		_headers = m._headers;
		_id = m._id;
		_body = m._body;
		_zo = m._zo;
		_tt = m._tt;
		_key = m._key;
		_mem = m._mem;
		_fd = m._fd;
	}
	return (*this);
}

int Minireq::miniparse(char c)
{
	if (_header == 1)
	{
		_state = 1;
		/*if (_fd > 1)
			write(_fd, &c, 1);*/
		_body += c;
		return (0);
	}
	_tt += c;
	if (_tt.size() > 2)
	{
		_zo += _tt[0];
		_tt.erase(0, 1);
	}
	if (_zo.size() > 2)
		_zo.erase(0, 1);
	if (_tt == "\r\n")
	{
		_mode = 0;
		_key.clear();
		if (_zo == "\r\n")
			_header = 1;//header end
		return (0);
	}
	if (c == ':')
		_mode = 1;
	if (std::isspace(c) || c == ':')
		return (0);
	if (_mode == 0)
		_key += c;
	else if (!_key.empty())
		_headers[_key] += c;
	return (0);
}

void Minireq::append(char c)
{
	//check for total body size
	/*if (_body.size() > MAX_IN_MEMORY)
		_fd = open(tempfile.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
	if (_fd > 1)
		write(_fd, &c, 1);
	else*/
	_body += c;
	//into file or body
}

bool	Minireq::getState() const
{
	return (_state);
}

map<string, string> Minireq::getHeaders() const
{
	return (_headers);
}

string&	Minireq::getBody()
{
	cout << "body size = " << _body.size() << endl;
	return (_body);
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

void	Minireq::setBody(const string& b)
{
	_body = b;
}

void	Minireq::setKey(const string& k)
{
	_key = k;
}

void	Minireq::setFd(const int& fd)
{
	_fd = fd;
}
