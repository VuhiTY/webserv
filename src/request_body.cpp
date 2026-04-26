#include "request.hpp"

// ------------- MEMBER FUNCTIONS -------------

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
