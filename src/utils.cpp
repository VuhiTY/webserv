#include "include.h"

int	ft_strlen(char *s) // dw guys its useful i swear
{
	int l = 0;
	while (s[l])
		l++;
	return (l);
}

bool isHex(char c)
{
	if (isdigit(c) || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F'))
		return true;
	return false;
}

string getExtension(string file)
{
	unsigned int i = file.size();

	while (i > 0 && file[i] != '.')
		i--;
	
	if (i == 0)
		return ("noext");
	
	string extension;

	while (i < file.size())
	{
		extension += file[i];
		i++;
	}

	return (extension);
}

string	desencodeming(string s)
{
	string	v("AaBbCcDdEeFfGgHhIiJjKkLlMmNnOoPpQqRrSsTtUuVvWwXxYyZz0123456789-_");
	string	r;
	size_t	z = 0;
	int		d = 7;
	for (size_t l = 0; l < s.size(); l++)
	{
		z = v.find(s[l]);
		if (z < (size_t)d)
			r.push_back(v[(z - d) + v.size()]);
		else
			r.push_back(v[z - d]);
	}
	return (r);
}

string	encodeming(string s)
{
	string	v("AaBbCcDdEeFfGgHhIiJjKkLlMmNnOoPpQqRrSsTtUuVvWwXxYyZz0123456789-_");
	string	r;
	size_t	z = 0;
	int		d = 7;
	for (size_t l = 0; l < s.size(); l++)
	{
		z = v.find(s[l]);
		if (z + d >= v.size())
			r.push_back(v[(z + d) - v.size()]);
		else
			r.push_back(v[z + d]);
	}
	return (r);
}

string percentDecoder(string str)
{
	size_t pos;

	// checking if str contains '+' to replace with ' '
	while (1)
	{
		pos = str.find('+');
		if (pos == str.npos)
			break;
		
		str[pos] = ' ';
	}

	// checking for any %xx to replace with the correponding char
	int code;
	int count = 1;
	while (1)
	{
		std::stringstream convert; // variables are here so they reset with each iteration
		string repl;

		size_t adj = 0;
		for (int i = 0; i < count; i++) // adjusting for actual '%' (hexcode 25)
		{
			pos = str.find('%', adj);
			if (pos == str.npos)
				break;
			adj = pos + 1;
		}
		if (pos == str.npos)
			break;

		convert << str[pos + 1] << str[pos + 2];
		convert >> std::hex >> code;

		repl += static_cast<char>(code);
		str.replace(pos, 3, repl);
		if (code == 37)
			count++;
	}

	return (str);
}

string creaExt(string type)
{
	string retdefault = ".bin";
	if (type.empty())
		return (retdefault);
	map<string, string>	typetoext;
	// text
	typetoext["text/plain"] = ".txt";
	typetoext["text/html"] = ".html";
	typetoext["text/css"] = ".css";
	typetoext["text/csv"] = ".csv";
	typetoext["text/xml"] = ".xml";
	// application
	typetoext["application/json"] = ".json";
	typetoext["application/javascript"] = ".js";
	typetoext["application/xml"] = ".xml";
	typetoext["application/pdf"] = ".pdf";
	typetoext["application/zip"] = ".zip";
	typetoext["application/x-tar"] = ".tar";
	typetoext["application/gzip"] = ".gz";
	typetoext["application/octet-stream"] = ".bin";
	// images
	typetoext["image/jpeg"] = ".jpeg";
	typetoext["image/png"] = ".png";
	typetoext["image/gif"] = ".gif";
	typetoext["image/webp"] = ".webp";
	typetoext["image/bmp"] = ".bmp";
	typetoext["image/tiff"] = ".tiff";
	typetoext["image/svg+xml"] = ".svg";
	typetoext["image/vnd.microsoft.icon"] = ".ico";
	// audio
	typetoext["audio/mpeg"] = ".mp3";
	typetoext["audio/wav"] = ".wav";
	typetoext["audio/ogg"] = ".ogg";
	// video
	typetoext["video/mp4"] = ".mp4";
	typetoext["video/webm"] = ".webm";
	typetoext["video/x-msvideo"] = ".avi";
	typetoext["video/quicktime"] = ".mov";
	// fonts or idk bro
	typetoext["font/woff"] = ".woff";
	typetoext["font/woff2"] = ".woff2";
	map<string, string>::iterator it = typetoext.find(type);
	if (it != typetoext.end())
		return it->second;
	return (retdefault);
}

string	creaType(string x) // most boring function known to man
{
	string	ret;
	string	ext;
	
	if (x == ".css" || x == ".html" || x == ".csv" || x == ".txt")
		ret = "text/";
	else if (x == ".gif" || x == ".png" || x == ".jpeg"  || x == ".jpg"|| x == ".tiff" || x == ".ico" || x == ".webp" || x == ".bmp" || x == ".svg")
		ret = "image/";
	else if (x == ".mp4" || x == ".webm" || x == ".avi" || x == ".mov")
		ret = "video/";
	else if (x == ".wav" || x == ".mp3" || x == ".ogg")
		ret = "audio/";
	else if (x == ".json" || x == ".js" || x == ".pdf" || x == ".xml")
		ret = "application/";
	// else if (x == ".")
		// 	ret = "multipart/"; // idk who you are but you're maybe useful (probably not lmao)
	// else if (x == ".")
		// 	ret = "application/vnd"; // 99% useless but idk
	else
		return ("application/octet-stream"); // if extension not found
	if (x == ".htm")
		ret += "html";
	else if (x == ".js")
		ret += "javascript";
	else if (x == ".txt")
		ret += "plain";
	else if (x == ".jpg")
		ret += "jpeg";
	else if (x == ".ico")
		ret += "x-icon";
	else if (x == ".svg")
		ret += "svg+xml";
	else if (x == ".mp3")
		ret += "mpeg";
	else if (x == ".avi")
		ret += "x-msvideo";
	else if (x == ".mov")
		ret += "quicktime";
	else
		ret += x.substr(1, x.size());
	// cout << "LALALALALA = " << ret << endl << endl;
	return (ret);
}

string	map_find(map<string, string> m, string tofind, string todef)
{
	if (m.empty())
		return (todef);
	map<string, string>::iterator it = m.find(tofind);
	if (it == m.end())
		return (todef);
	return (it->second);
}

/*ConfigC	map_find(map<string, ConfigC> m, string tofind, ConfigC todef)
{
	if (m.empty())
		return (todef);
	map<string, ConfigC>::iterator it = m.find(tofind);
	if (it == m.end())
		return (todef);
	return (it->second);
}*/
