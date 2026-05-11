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
	return (0);
}

int Request::isvalid() const
{
	//cout << "'" << _method << "'\n'" << _path << "'\n'" << _HTTPVersion << "'" << endl;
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

	return (0);
}

void Request::complete()
{
	_isComplete = true;
}

/// GETTERS
const string& Request::getMethod()
{
	return (_method);
}

const string& Request::getPath()
{
	return (_path);
}

const string& Request::getHTTPVersion()
{
	return (_HTTPVersion);
}

const map<string, string>& Request::getHeaders()
{
	return (_headers);
}

const map<string, string>& Request::getCookies()
{
	return (_cookies);
}

const string& Request::getBody()
{
	if (_mnreq.empty())
	{
		//cout << "bigreq = " << _body.size() << endl;
		return (_body);
	}
	//cout << _body.size() << " / minireq(" << _mnreq.size() << ")" << endl;
	return (_mnreq[0].getBody());
}

pollfd& Request::getSock()
{
	return (_sock);
}

string	Request::getLastPath()
{
	return (_lastpath);
}

string& Request::getBuff()
{
	return (_buff);
}

string& Request::getToSend()
{
	return (_toSend);
}

string& Request::getIdin()
{
	return (_idin);
}

string&	Request::getIdout()
{
	return (_idout);
}

size_t	Request::getSentSize()
{
	return (_sentSize);
}

size_t	Request::getBodySize()
{
	return (_bodySize);
}

size_t	Request::getCurBodySize()
{
	return (_curBodySize);
}

size_t	Request::getHeaderEnd()
{
	return (_headerEnd);
}

bool	Request::isComplete()
{
	return (_isComplete);
}

bool	Request::isChunk()
{
	return (_chunked);
}

bool	Request::isCgiComplete()
{
	return (_cgiComplete);
}

bool Request::isMultipart()
{
	return (_multipart);
}

bool Request::getDisk()
{
	return (_disk);
}

int Request::getCode()
{
	return (_code);
}

int	Request::getRed()
{
	return (_red);
}

int Request::getFdin()
{
	return (_fdin);
}

int Request::getFdout()
{
	return (_fdout);
}

vector<Minireq>& Request::getMinireq()
{
	return (_mnreq);
}

int Request::getFd()
{
	if (_fdin > 1)
	{
		write(_fdin, _body.c_str(), _body.size());
		_body.erase(0, _body.size());
		close(_fdin);
		_fdin = _inout[0];
		if (_inout[0] == -1)
			_fdin = open(_idin.c_str(), O_RDONLY);
	}
	return _fdin;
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

void Request::setDisk(bool d)
{
	_disk = d;
}

void Request::setCgiComplete(bool cc)
{
	_cgiComplete = cc;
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

void	Request::setFdout(int fd)
{
	_fdout = fd;
}

void Request::killtmp()
{
	if (_fdin > 1)
	{
		if (access(_idin.c_str(), F_OK) == 0)
			std::remove(_idin.c_str());
	}
	if (_fdout > 1)
	{
		close(_fdout);
		_fdout = -1;
		if (access(_idout.c_str(), F_OK) == 0)
			std::remove(_idout.c_str());
	}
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

Request::Request(pollfd sock, bool disk) :
	// Base info
	_disk(disk), _sock(sock), _code(0),
	// Request - Header
	_headerEnd(string::npos),
	// Request - Body
	_mode(0), _end(false), _multiparse(false), _multiparseend(false),
	_lastChunkSaid(string::npos), _bodySize(string::npos), _curBodySize(0),
	// Status values
	_chunked(false), _multipart(false), _cgiComplete(false), _isComplete(false),
	// Sendback
	_sentSize(0),
	// public
	_block(false), _payload(string::npos)
{
	_red = false;
	_retbody = true;

	_idin = "Data/sys/memory/";
	string characters = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789";
	for (int k = 0; k < 10; k++)
		_idin.push_back(characters[roulette() % characters.size()]);
	_idout = _idin + "_1";
	_fdout = -1;
	_idin += "_0";
	_fdin = -1;
	_inout[0] = -1;
	_inout[1] = -1;
}

Request::~Request() {}
