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

int Request::parseChunked()
{
	if (!isChunk())
	{
		size_t tocopy = _buff.size();
		if (_bodySize != string::npos && _curBodySize + tocopy > _bodySize)
			tocopy = _bodySize - _curBodySize;

		append(_buff, 0, tocopy);
		_curBodySize += tocopy;
		_buff.erase(0, tocopy);

		if (_bodySize != string::npos && _curBodySize >= _bodySize)
			return (complete(), 0);
		return (1);
	}
	for (size_t i = 0; i < _buff.size(); i++)
	{
		if (_lastChunkSaid == string::npos)
		{
			if (_mode == 0 && _buff[i] == '\r')
				_mode = 1;
			else if (_mode == 1 && _buff[i] == '\n')
			{
				_mode = 0;
				std::stringstream ss(_hex);
				ss >> std::hex >> _lastChunkSaid;
				_hex.clear();
				if (_lastChunkSaid == 0)
				{
					_end = true;
				}
				_lastChunkSaid++;
			}
			else if (_mode == 0 && isHex(_buff[i]))
				_hex += _buff[i];
			else
				return (complete(), 0);//error fr
		}
		else
		{
			if (_lastChunkSaid == 0)
			{
				if (_buff[i] != '\n')
					return (complete(), 0);//error fr
				_lastChunkSaid = string::npos;
				if (_end == true)
				{
					_buff.erase(0, 1);
					// if (!_buff.empty())
					// 	cout << C::rgb(255, 0, 174) << _buff.size() << "'" << _buff << "'" << C::e << endl;
					return (complete(), 0);
				}
			}
			else if (_lastChunkSaid == 1)
			{
				if (_buff[i] != '\r')
					return (cout << "help", complete(), 0);//error fr
				_lastChunkSaid = 0;
			}
			else
			{
				append(_buff[i]);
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
	const char* buf = _fullheader.c_str();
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
	//Check for multipart-form-data
	string fulltype = map_find(_headers, "Content-Type", "");
	if (!fulltype.empty())
	{
		if (find_attribute(fulltype, "") == "multipart/form-data")
			_multipart = true;
	}
	if (_multipart)
	{
		/*string type = find_attribute(fulltype, "");
		cout << "type = '" << type << "'" << endl;*/
		string findkey = "boundary=";
		size_t fboundary_start = fulltype.find(findkey);
		if (fboundary_start == string::npos)
			cout << "HELP ME WHAT THE MULTIPART" << endl;
		fboundary_start += findkey.size();
		size_t fboundary_end = fulltype.find(";", fboundary_start);
		if (fboundary_end == string::npos)
			fboundary_end = fulltype.size();
		boundary = "--" + fulltype.substr(fboundary_start, fboundary_end - fboundary_start);
		boundary_end = boundary;
	}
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

/*int webserv::handlePOSTmultipart(string type, string body, string& creation)
{
	bool print = false;

	// finds the boundary for a multipart form data
	string key = "boundary=";
	size_t boundary_start = type.find(key);
	if (boundary_start == string::npos)
		return (401);
	boundary_start += key.size();
	size_t boundary_end = type.find(";", boundary_start);
	if (boundary_end == string::npos)
		boundary_end = type.size();
	if (boundary_end - boundary_start < 1)
		return (400);
	string boundary = "--" + type.substr(boundary_start, boundary_end - boundary_start);
	if (print)
		cout << "'" << boundary << "'" << endl;
	string creasave = creation;

	// read through all subrequests
	boundary_start = body.find(boundary);
	size_t boundary_last = body.find(boundary + "--", boundary_start + 1);
	if (boundary_start == string::npos || boundary_last == string::npos)
		return (400);
	boundary_end = body.find(boundary, boundary_start + 1);
	int wrote = 0;
	while (boundary_end != string::npos)
	{
		// extract subrequest headers
		if (print)
			cout << "SUBREQUEST" << endl;
		string sub = body.substr(boundary_start + boundary.size(), boundary_end - (boundary_start + boundary.size()));
		size_t header_end = sub.find("\r\n\r\n");
		if (header_end == string::npos)
			continue;
		string subheader = sub.substr(0, header_end);
		if (subheader.size() >= 2 && subheader.substr(0, 2) == "\r\n")
			subheader.erase(0, 2);
		map<string, string> headers;
		string key;
		int mode = 0;
		for (size_t i = 0; i < subheader.size(); i++)
		{
			if (i + 1 < subheader.size() && subheader[i] == '\r' && subheader[i + 1] == '\n')
			{
				if (print && !key.empty())
					cout << "'" << key << "' : '" << headers[key] << "'" << endl;
				mode = 0;
				key.clear();
				i++;
			}
			if (subheader[i] == ':')
				mode = 1;
			if (subheader[i] == ':' || std::isspace(subheader[i]))
				continue;
			if (!mode)
				key.push_back(subheader[i]);
			else if (!key.empty())
				headers[key].push_back(subheader[i]);
		}

		// parse subrequest headers -> filename + extension
		string filename;
		string extension = creaExt(headers["Content-Type"]); // default to .bin
		string holder = headers["Content-Disposition"];
		if (!holder.empty())
		{
			filename = find_attribute(holder, "filename");
			string found_ext = getExtension(filename);
			if (found_ext != "noext")
			{
				filename = filename.substr(0, filename.find(found_ext));
				extension = found_ext;
			}
			if (!filename.empty())
				filename = abs_rel(redirect, "./" + filename);
		}
		if (print)
			cout << "--> '" << filename << "' + '" << extension << "'" << endl;

		// upload subrequest
		creation = creasave;
		string subbody = sub.substr(header_end + (4), sub.size() - (header_end + (4)));
		if (subbody.size() >= 2 && subbody.substr(subbody.size() - 2, 2) == "\r\n")
			subbody.erase(subbody.size() - 2, 2);
		if (!subbody.empty() && handlePOSTwrite(filename, extension, subbody, creation) == 201)
			wrote = 1;

		// repeat
		boundary_start = boundary_end;
		boundary_end = body.find(boundary, boundary_start + 1);
	}
	return (200 + wrote);
}*/

int Request::miniparse(char c)
{
	//string body;
	if (header == 1)
	{
		_body += c;
		return (0);
	}
	tt += c;
	if (tt.size() > 2)
	{
		zo += tt[0];
		tt.erase(0, 1);
	}
	if (zo.size() > 2)
		zo.erase(0, 1);
	if (tt == "\r\n")
	{
		mode = 0;
		key.clear();
		if (zo == "\r\n")
			header = 1;//header end
		return (0);
	}
	cout << c;
	if (c == ':')
		mode = 1;
	if (std::isspace(c) || c == ':')
		return (0);
	if (mode == 0)
		key += c;
	else if (!key.empty())
		headers[key] += c;
	return (0);
}

int Request::multiparse(char c)
{
	bool print = false;
	if (multiparseend == true)
		return (0);
	if (print && std::isprint(c))
		cout << C::r << c << C::e;
	tocmp += c;
	if (tocmp.size() > boundary.size())
	{
		if (print)
			cout << "'" << tocmp << "'\n'" << boundary << "'" << endl;
		bdend += tocmp[0];
		tocmp.erase(0, 1);
	}
	if (bdend.size() > 2)
		bdend.erase(0, 1);
	if (bdend == "--" && tocmp == boundary_end)//ignore whatever follows
	{
		multiparseend = true;
		return (0);
	}
	if (tocmp == boundary)
	{
		header = 0;
		mode = 0;
		headers.clear();
		key.clear();
		zo.clear();//zero, one
		tt.clear();//two, three
		//activate new minireq
		multipar = true ;
		cout << "multiactivate" << endl;
		return (0);
	}
	//if no active minireq
	if (multipar)
	{
		miniparse(c);
	}
	return (0);
	//minireq.parse(c);
}

void Request::append(char c)
{
	//receive string/char
	//parse it for multipart-form-data
	if (_multipart)
	{
		multiparse(c);
		return ;
	}
	//check for total body size
	/*if (_body.size() > MAX_IN_MEMORY)
		_fd = open(tempfile.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
	if (_fd > 1)
		write(_fd, &c, 1);
	else*/
	_body += c;
	//into file or body
}

void Request::append(string str, size_t start, size_t len)
{
	if (start == string::npos || start >= str.size())
		return ;
	if (len == string::npos || str.size() < len)
		len = str.size();
	for (size_t i = start; i < len; i++)
		append(str[i]);
}

/*void write_all(int fd, const char* data, size_t len)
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
}*/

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
	_multipart = false;
	_end = false;
	_mode = 0;

	multipar = false;
	multiparseend = false;

	string characters = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789";
	for (int k = 0; k < 10; k++)
		_id.push_back(characters[roulette() % characters.size()]);
}
