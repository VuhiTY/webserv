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

int	chckName(string s)
{
	string	v("AaBbCcDdEeFfGgHhIiJjKkLlMmNnOoPpQqRrSsTtUuVvWwXxYyZz0123456789-_");
	for (size_t l = 0; l < s.size(); l++)
	{
		if (v.find(s[l]) == string::npos)
			return (1);
	}
	return (0);
}
