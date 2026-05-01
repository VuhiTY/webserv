#include "request.hpp"

// ------------- MEMBER FUNCTIONS -------------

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
		//_multipart = false;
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
		boundary = fulltype.substr(fboundary_start, fboundary_end - fboundary_start);
		boundary_end = boundary + "--";
		boundary = boundary;
	}
	_fullheader.erase(0, _fullheader.size());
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
