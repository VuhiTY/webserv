#include "request.hpp"

// ------------- MEMBER FUNCTIONS -------------

int Request::printRequest()
{
	cout << _method << " " << _path << " " << _HTTPVersion << endl;

	map<string, string>::iterator it = _headers.begin();
	while (it != _headers.end())
	{
		cout << it->first << ": " << it->second << endl;
		it++;
	}
	// cout << _body << endl << endl;
	return 0;
}

int Request::isvalid() const
{
	// cout << "'" << _method << "'\n'" << _path << "'\n'" << _HTTPVersion << "'" << endl;
	// hard code
	/*if (_method == "0" && (_path.empty() || _path == ".") && _HTTPVersion.empty())
		return 1;*/
	// checking method
	if (_method.empty())
		return (cout << "METHOD ERROR\n", 400);
	//checking path
	if (_path.empty())
		return (cout << "PATH ERROR\n", 400);
	// checking version
	if (_HTTPVersion != "HTTP/1.0" && _HTTPVersion != "HTTP/1.1")
		return (cout << "VERSION ERROR\n", 400);

	return 0;
}

void Request::complete()
{
	_isComplete = true;
}

/*void Request::parseContentLengthBody(const char* buf, size_t size)
{
	size_t len = _contentLength;

	if (size < len)
	{
		// not all body received yet
		len = size;
	}

	if (_fd != -1)
		write_all(_fd, buf, len);
	else
		_body.append(buf, len);
}

void Request::parseChunkedBody(const char* buf, size_t size)
{
	size_t i = 0;

	while (i < size)
	{
		// read chunk size in hex
		const char* start = buf + i;

		while (i < size && isHex(buf[i]))
			i++;

		std::string hex(start, buf + i);
		int chunk = std::stoi(hex, nullptr, 16);

		if (chunk == 0)
			break;

		// skip \r\n
		i += 2;

		// ensure full chunk is available
		if (i + chunk > size)
			return; // wait for next recv()

		if (_fd != -1)
			write_all(_fd, buf + i, chunk);
		else
			_body.append(buf + i, chunk);

		i += chunk + 2; // skip data + \r\n
	}
}*/

int Request::parseChunked()
{
	//std::string& buff = req.getBuff();
	if (!isChunk())
	{
		//cout << "nochunk" << endl;
		size_t tocopy = _buff.size();
		if (_bodySize != string::npos && _curBodySize + tocopy > _bodySize)
			tocopy = _bodySize - _curBodySize;

		_body.append(_buff, 0, tocopy);
		_curBodySize += tocopy;
		_buff.erase(0, tocopy);

		//cout << "'" << _curBodySize << "'";
		/*if (_bodySize != string::npos)
			cout << " >= " << _bodySize << endl;*/
		//cout << C::r << "'" << _body << "'" << C::e << endl;
		if (_bodySize != string::npos && _curBodySize >= _bodySize)
			return (complete(), 0);
		/*else if (_bodySize == string::npos && _body.find("\r\n\r\n") != string::npos)
			return (complete(), 0);*/
		return (1);
	}

	//is end? is hex? is body
	//size_t i = 0;
	//cout << "chunk:\n" << C::r << "'" << _buff << "'" << C::e << endl;
	/*bool end = false;
	int mode = 0;
	string hex;*/
	//size_t i;
	for (size_t i = 0; i < _buff.size(); i++)
	{
		//cout << "'" << _buff[i] << "'";
		if (_lastChunkSaid == string::npos)
		{
			if (_mode == 0 && _buff[i] == '\r')
			{
				//cout << "cr";
				_mode = 1;
			}
			else if (_mode == 1 && _buff[i] == '\n')
			{
				//cout << "n:";
				_mode = 0;
				std::stringstream ss(_hex);
				ss >> std::hex >> _lastChunkSaid;
				_hex.clear();
				//stringofhex -> _lastChunkSaid;
				if (_lastChunkSaid == 0)
				{
					//_lastChunkSaid = 1;
					_end = true;
				}
				_lastChunkSaid++;
			}
			else if (_mode == 0 && isHex(_buff[i]))
			{
				//cout << _buff[i];
				_hex += _buff[i];
			}
			else
				return (complete(), 0);//error fr
		}
		else
		{
			if (_lastChunkSaid == 0)
			{
				//cout << "n\n";
				if (_buff[i] != '\n')
					return (complete(), 0);//error fr
				_lastChunkSaid = string::npos;
				if (_end == true)
				{
					_buff.erase(0, 1);
					return (complete(), 0);
				}
			}
			else if (_lastChunkSaid == 1)
			{
				//cout << "r";
				if (_buff[i] != '\r')
					return (cout << "help", complete(), 0);//error fr
				_lastChunkSaid = 0;
			}
			else
			{
				//cout << _buff[i];
				_body += _buff[i];
				_lastChunkSaid--;
			}
		}
	}
	_buff.erase(0, _buff.size());
	return (1);
}

bool content_length(const std::string& s, size_t& out)
{
	if (s.empty())
		return false;

	for (size_t i = 0; i < s.size(); i++)
	{
		if (!isdigit(s[i]))
			return false;
	}

	std::stringstream ss(s);
	long long tmp;
	ss >> tmp;

	if (tmp < 0)
		return false;

	out = static_cast<size_t>(tmp);
	return true;
}

void Request::HTTParse()
{
	//cout << C::b << "'" << _fullheader << "'" << C::e << endl;
	const char* buf = _fullheader.c_str();
	/*const char* ptr = _buff.c_str();
	size_t buf_size = _buff.size();*/
	// first call returns method
	_method = _HTTParseElement(buf);
	// second call returns path
	_path = percentDecoder(_HTTParseElement(buf));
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
	_cookieParse();

	//Check for chunked
	_lastChunkSaid = string::npos;
	map<string, string>::iterator it = _headers.find("Transfer-Encoding");
	if (it != _headers.end() && it->second == "chunked")
		foundChunk();
	//Check for content-length
	it = _headers.find("Content-Length");
	if (it != _headers.end())
		content_length(it->second, _bodySize);
	if (!isChunk() && _bodySize == string::npos)
		_bodySize = 0;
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
}

/*string& Request::append(char *buff, size_t len)
{
	if (buff == NULL)
		return (_buff);
	if (_buff.size() + len >= MAX_IN_MEMORY)
	{
		size_t towrite = _buff.size() - len;
		if (len > _buff.size())
			towrite = _buff.size();
		_inMemory += towrite;
		int fd = open(_id.c_str(), O_WRONLY | O_CREAT | O_APPEND, 0644);
		write(fd, _buff.c_str(), towrite);
		_buff.erase(0, towrite);
		_buff.append(buff, len);
	}
	return (_buff);
}*/

void write_all(int fd, const char* data, size_t len)
{
	size_t total = 0;

	while (total < len)
	{
		ssize_t n = write(fd, data + total, len - total);

		if (n <= 0)
			throw std::runtime_error("write failed");

		total += n;
	}
}

string& Request::append(char *buff, size_t len)
{
	if (!buff || len == 0)
		return _buff;

	// Always ensure buffer has headroom (your "len * 2 idea")
	// NOTE: this should be used at recv level, not storage level
	_buff.reserve(_buff.size() + len * 2);

	// If we are still in memory mode
	if (_fd == -1)
	{
		if (_headerEnd == string::npos || _buff.size() + len <= MAX_IN_MEMORY)
		{
			_buff.append(buff, len);
			return _buff;
		}

		// Switch to file mode ONCE
		_fd = open(_id.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
		if (_fd < 0)
			throw std::runtime_error("open failed");

		// Flush existing buffer safely
		write_all(_fd, _buff.data(), _buff.size());
		_buff.clear();
	}

	// File mode: stream directly
	write_all(_fd, buff, len);

	return _buff;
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

size_t Request::getBodySize()
{
	return _bodySize;
}

size_t Request::getCurBodySize()
{
	return _curBodySize;
}

size_t Request::getHeaderEnd()
{
	return (_headerEnd);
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

void Request::setHeaderEnd(size_t headerEnd)
{
	if (headerEnd != string::npos)
	{
		_fullheader.append(_buff, 0, headerEnd);
		headerEnd += 4;
		_buff.erase(0, headerEnd);
	}
	_headerEnd = headerEnd;
}

// ------------- CONSTRUCTORS & DESTRUCTORS ------------

// Request::Request() {}
static int	roulette(void)
{
	int	static	hehe = 0;
    srand(static_cast<unsigned>(time(0) + hehe));
    hehe += 1;
	if (hehe >= 10000)
		hehe = 0;
	return ((rand()));
}

Request::Request(pollfd sock)
	: _isComplete(false), _chunked(0), _sentSize(0),  _code(0), _headerEnd(string::npos), _curBodySize(0), _bodySize(string::npos)
{
	_sock = sock;
	_fd = -1;
	_end = false;
	_mode = 0;
	string characters = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789";
	for (int k = 0; k < 10; k++)
		_id.push_back(characters[roulette() % characters.size()]);
}
