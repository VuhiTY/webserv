#include "minireq.hpp"

Minireq::Minireq(string id) : _id(id), _state(0), _header(0), _mode(0), _mem(0), _bodysize(0), _fd(-1)
{
	/*string file = "Data/database/sus.png";
	_fd = open(file.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);*/
}
Minireq::Minireq(const Minireq& m) :
 _id(m._id), _state(m._state), _header(m._header), _mode(m._mode), _headers(m._headers),
 _filename(m._filename), _ext(m._ext), _body(m._body), _zo(m._zo), _tt(m._tt),
 _key(m._key), _mem(m._mem), _bodysize(m._bodysize), _fd(m._fd) {}
Minireq::~Minireq()
{
	if (_fd > 1)
		close(_fd);
}
Minireq& Minireq::operator=(const Minireq& m)
{
	if (this != &m)
	{
		_id = m._id;
		_state = m._state;
		_header = m._header;
		_mode = m._mode;
		_headers = m._headers;
		_filename = m._filename;
		_ext = m._ext;
		_body = m._body;
		_zo = m._zo;
		_tt = m._tt;
		_key = m._key;
		_mem = m._mem;
		_bodysize = m._bodysize;
		_fd = m._fd;
	}
	return (*this);
}

int Minireq::miniparse(char c)
{
	if (_header == 1)
	{
		_state = 1;
		_bodysize++;
		append(c);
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
		{
			_header = 1;//header end
			string fulltype = map_find(_headers, "Content-Type", "");
			if (!fulltype.empty())
			{
				string type = find_attribute(fulltype, "");
				_ext = creaExt(type);
				_id += _ext;
			}
			//string filename;
			//string extension = creaExt(_headers["Content-Type"]); // default to .bin
			string holder = _headers["Content-Disposition"];
			if (!holder.empty())
			{
				_filename = find_attribute(holder, "filename");
				string found_ext = getExtension(_filename);
				if (found_ext != "noext")
				{
					_filename = _filename.substr(0, _filename.find(found_ext));
					_ext = found_ext;
				}
				/*if (!filename.empty())
					filename = abs_rel(redirect, "./" + filename);*/
			}
		}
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
	//receive string/char
	//check for total body size
	//if (_fd <= 1 && _body.size() > MAX_IN_MEMORY)
	if (_fd <= 1 && _body.size() > MAX_IN_MEMORY)
	{
		/*if (!_filename.empty())
			_id = "Data/database/" + _filename + _ext;*/
		_fd = open(_id.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
	}
	if (_fd > 0 && _body.size() > MAX_IN_MEMORY)
	{
		write(_fd, _body.c_str(), _body.size());
		_body.erase(0, _body.size());
		_body += c;
		return ;
	}
	_body += c;
	return ;
	if (_fd > 1)
		write(_fd, &c, 1);
	else
		_body += c;
	//into file or body
}

int		Minireq::remove()
{
	if (_fd <= 1)
		return (0);
	close(_fd);
	_fd = -1;
	if (access(_id.c_str(), F_OK) == 0)
		return (std::remove(_id.c_str()));
	return (0);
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
	if (_fd > 1)
	{
		write(_fd, _body.c_str(), _body.size());
		_body.erase(0, _body.size());
	}
	//cout << "body size = " << _body.size() << endl;
	return (_body);
}

string	Minireq::getFilename() const
{
	return (_filename);
}

string	Minireq::getExt() const
{
	return (_ext);
}

string	Minireq::getId() const
{
	return (_id);
}

size_t	Minireq::size() const
{
	return (_bodysize);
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
