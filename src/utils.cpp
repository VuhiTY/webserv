#include "include.h"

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

	return extension;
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
