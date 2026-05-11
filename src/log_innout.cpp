#include "webserv.hpp"

Session*	webserv::session_exist(string sesId)
{
	//string sesId = sessionId;
	if (sesId.empty())
		return (NULL);
	for (vector<Session>::iterator it = _ses.begin(); it != _ses.end(); it++)
	{
		if (it->getId() == sesId)
			return (&(*it));
	}
	return (NULL);
}

User*	webserv::session_user_exist(string sesId)
{
	//string sesId = sessionId;
	if (sesId.empty())
		return (NULL);
	for (vector<Session>::iterator it = _ses.begin(); it != _ses.end(); it++)
	{
		if (it->getId() == sesId)
		{
			if (it->getUser())
				return (it->getUser());
			return (NULL);
		}
	}
	return (NULL);
}

static int	chckName(string s)
{
	string	v("AaBbCcDdEeFfGgHhIiJjKkLlMmNnOoPpQqRrSsTtUuVvWwXxYyZz0123456789-_");
	for (size_t l = 0; l < s.size(); l++)
	{
		if (v.find(s[l]) == string::npos)
			return (1);
	}
	return (0);
}

int		webserv::switch_theme(Request& req)
{
	map<string, string> gotCookies = req.getCookies();
	string	theme_value = "dark";
	User* found_user = session_user_exist(req._sessionId);
	if (found_user)
	{
		if (found_user->toggleTheme() == 0)
			theme_value = "light";
		found_user->save();
	}
	if (!gotCookies.empty() && !found_user)
	{
		map<string, string>::iterator it = gotCookies.find("theme");
		if (it != gotCookies.end())
		{
			if (it->second == "dark")
				theme_value = "light";
		}
	}
	string	content = "Set-Cookie: ";
	content += "theme=" + theme_value;
	req._cookie.push_back(content);
	return (200);
}

int webserv::handleLOGOUT(Request& req)
{
	string sesId = req._sessionId;
	if (sesId.empty())
		return (204);
	User*	found = session_user_exist(req._sessionId);
	if (!found)
		return (204);
	found->save();
	map<string, string>	cook = req.getCookies();
	req._cookie.clear();
	for (map<string, string>::iterator it = cook.begin(); it != cook.end(); it++)
	{
		string	content = "Set-Cookie: ";
		content += it->first;
		content += "=";
		content += it->second;
		content += "; Max-Age=0; Path=/";
		req._cookie.push_back(content);
	}
	req._location = "/";
	return (303);
}

int webserv::handleLOGIN(Request& req, string _body)
{
	User usr(_body);

	if (session_user_exist(req._sessionId))
		return (200);
	if (!usr.valid)
		return (500);
	string path("Data/users/" + encodeming(usr.getName()) + ".json");
	std::ifstream file(path.c_str());
	if (!file)
	{
		req._redirect = "Data/sys/psw.json";
		return (200);
	}

	webconfig jsparse;
	jsparse.up_path(path.c_str());

	int err = 0;
	ConfigC info = jsparse.parse(&err);

	if (err == 1)
		return (500);
	try
	{
		if (info["name"].get<string>() != usr.getName() || info["psw"].get<string>() != usr.getPsw())
		{
			req._redirect = "Data/sys/psw.json";
			return (200);
		}
	}
	catch (...)	{}
	User nusr(info);
	if (c[getSp()].find("Save"))
		nusr.addToInfo("save", c[getSp()]["Save"].getStr());
	nusr.save();

	req._redirect = "Data/sys/scss.json";
	req._location = "Data/sys/scss.json";
	// Create session and add to list
	for (size_t i = 0; i < _usr.size(); i++)
	{
		if (_usr[i] == nusr)
		{
			_ses.push_back(Session(&_usr[i]));
			string	content = "Set-Cookie: sessionId=";
			content += _ses.back().getId();
			content += "; Path=/";
			req._cookie.push_back(content);
			return (200);// needs to be 200 to fit the js
		}
	}
	// Fill info first
	_usr.push_back(nusr);
	_ses.push_back(Session(&_usr.back()));
	string	content = "Set-Cookie: sessionId=";
	content += _ses.back().getId();
	content += "; Path=/";
	req._cookie.push_back(content);
	return (200);
}

int	webserv::handleSIGNUP(Request& req, string filename, string path, string b)
{
	(void)req;
	User name(b);
	if (!name.valid)
		return (cout << "Invalid signup" << endl, 500);
	if (chckName(name.getName()) == 1)
	{
		req._redirect = "Data/sys/inv_char.json";
 		return (200);
	}
	if (path.find("..") != std::string::npos)
 		return (403);
	filename += encodeming(name.getName());
	filename += ".json";
	if (access(filename.c_str(), F_OK) == 0)
	{
		req._redirect = "Data/sys/usr_taken.json";
		return (200);
	}
	if (c[getSp()].find("Save"))
		name.addToInfo("save", c[getSp()]["Save"].getStr());
	if (name.save())
		return (500);
	req._redirect = "Data/sys/scss.json";
	return (200);
}

int	webserv::handleSIGNOUT(Request& req)
{
	string filename = "Data/users/";
	User*	usr = session_user_exist(req._sessionId);
	if (!usr)
		return (200);
	filename += encodeming(usr->getName());
	filename += ".json";
	string mama = filename.substr(0, filename.find_last_of("/"));
	if (access(filename.c_str(), F_OK) != 0)
		return (404);
	if (access(mama.c_str(), W_OK) != 0 || access(mama.c_str(), X_OK) != 0)
		return (403);
	int code = handleLOGOUT(req);
	if (!usr->getPfp().empty())
	{
		if (std::remove(usr->getPfp().c_str()))
			return (cout << "getPfp " << endl, 500);
	}
	if (std::remove(filename.c_str()))
		return (cout << "filename " << endl, 500);
	for (vector<User>::iterator it = _usr.begin(); it != _usr.end(); ++it)
	{
		if (*it == *usr)
		{
			_usr.erase(it);
			break ;
		}
	}
	string sesId = req._sessionId;
	for (vector<Session>::iterator it = _ses.begin(); it != _ses.end(); it++)
	{
		if (it->getId() == sesId)
		{
			_ses.erase(it);
			break ;
		}
	}
	return (code);
}
