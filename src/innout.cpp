#include "webserv.hpp"

int webserv::handleLOGIN(string _body)
{
	User usr(_body);
	(void)usr;
	//user usr(_body);

	string path("Data/users/" + usr.getName() + ".json");
	std::ifstream file(path.c_str());
	if (!file)
		return 404;

	webconfig jsparse;
	jsparse.up_path(path.c_str());

	int err = 0;
	ConfigC info = jsparse.parse(&err);

	if (err == 1)
		return 500;

	if (info["uname"].getStr() != usr.getName())
		return 401;

	if (info["psw"].getStr() != usr.getPsw())
		return 401;

	redirect = "Data/Title.html";
	// Create session and add to list
	for (size_t i = 0; i < _usr.size(); i++)
	{
		if (_usr[i] == usr)
		{
			_usr[i].setRemember(usr.getRemember());
			_ses.push_back(Session(&_usr[i]));
			_cookie.push_back(_ses.back().getSetC());
			_ses.back().upCookie(_cookie);
			return 302;
		}
	}
	// Fill info first
	_usr.push_back(usr);
	_ses.push_back(Session(&_usr.back()));
	_cookie.push_back(_ses.back().getSetC());
	_ses.back().upCookie(_cookie);

	return 302;
}

#include "webserv.hpp"

static string	desencodeming(string s)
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

static string	encodeming(string s)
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

int webserv::handleLOGINnnn(string _body)
{
	User usr(_body);
	(void)usr;
	//user usr(_body);

	string path("Data/users/" + encodeming(usr.getName()) + ".json");
	std::ifstream file(path.c_str());
	if (!file)
	{
		redirect = "Data/sys/psw.json";
		return (200);
	}

	webconfig jsparse;
	jsparse.up_path(path.c_str());

	int err = 0;
	ConfigC info = jsparse.parse(&err);

	if (err == 1)
		return (500);
	cout << info["uname"].getStr() << "  :  " << usr.getName() << endl << info["psw"].getStr() << "  :  " << usr.getPsw() << endl << endl;
	if (info["uname"].getStr() != usr.getName())
		return (401);

	if (info["psw"].getStr() != usr.getPsw())
		return (401);

	// redirect = "Data/Title.html";
	redirect = "Data/sys/scss.json";
	// Create session and add to list
	for (size_t i = 0; i < _usr.size(); i++)
	{
		if (_usr[i] == usr)
		{
			_usr[i].setRemember(usr.getRemember());
			_ses.push_back(Session(&_usr[i]));
			_cookie.push_back(_ses.back().getSetC());
			_ses.back().upCookie(_cookie);
			return (302);
		}
	}
	// Fill info first
	_usr.push_back(usr);
	_ses.push_back(Session(&_usr.back()));
	_cookie.push_back(_ses.back().getSetC());
	_ses.back().upCookie(_cookie);

	return (302);
}