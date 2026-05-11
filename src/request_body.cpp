#include "request.hpp"

// ------------- MEMBER FUNCTIONS -------------

int Request::multiparse(char c)
{
	if (_multiparseend == true)
		return (0);
	bdend += c;
	if (bdend.size() > 2)
	{
		tocmp += bdend[0];
		bdend.erase(0, 1);
	}
	if (tocmp.size() > boundary.size())
	{
		zo += tocmp[0];
		tocmp.erase(0, 1);
		if (zo.size() > 4)
			zo.erase(0,1);
	}
	else
		return (0);
	if (bdend == "--" && tocmp == boundary)//ignore whatever follows
	{
		_multiparseend = true;
		//cout << "hit";
		return (0);
	}
	if (tocmp == boundary)
	{
		tocmp.erase(0, boundary.size());
		/*tocmp += bdend;
		bdend.clear();*/

		//activate new minireq
		_multiparse = true ;
		std::stringstream ss(_hex);
		ss << "_" << _mnreq.size();
		Minireq a(ss.str());
		_mnreq.push_back(a);
		return (0);
	}
	if (_multiparse && !_mnreq.empty())
		_mnreq[0].miniparse(zo[0]);
	return (0);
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
		{
			cout << _curBodySize << "/" << _bodySize << endl;
			return (complete(), 0);
		}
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

void Request::append(char c)
{
	//receive string/char
	//parse it for multipart-form-data
	//_multipart = false;
	if (_payload != string::npos && _payload == 0)
	{
		_payload = string::npos;
		_block = true;
		while (_mnreq.size() > 0)
		{
			_mnreq[0].remove();
			_mnreq.erase(_mnreq.begin());
		}// clear multipart
		_body.erase(0, _body.size());
		if (_fdin > 0)
		{
			close(_fdin);
			_fdin = -1;
			if (access(_idin.c_str(), F_OK) == 0)
				std::remove(_idin.c_str());
		}// clear body tmpfile
		_code = 413;
	}
	if (_block)
		return ;
	--_payload;
	if (_multipart)
	{
		multiparse(c);
		return ;
	}
	//check for total body size
	if (_fdin <= 1 && _body.size() > MAX_IN_MEMORY)
	{
		cout << "open(" << _disk << ")\n" << std::flush;
		if (_disk)
			_fdin = open(_idin.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
		/*else
		{
			pipe(_inout);
			_fdin = _inout[1];
		}*/
	}
	if (_fdin > 0 && _body.size() > MAX_IN_MEMORY)
	{
		_body += c;
		cout << "(" << std::flush;
		// FORCE LIMIT ELSE PIPE BLOCKS
		write(_fdin, _body.c_str(), _body.size());
		cout << ")\n" << std::flush;
		_body.erase(0, _body.size());
		//_body += c;
		return ;
	}
	if (_body.size() > MAX_IN_MEMORY)
		cout << "\r\033[K" << _body.size() << std::flush;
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
