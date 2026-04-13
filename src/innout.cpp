#include "webserv.hpp"

Session*	webserv::session_exist()
{
	string sesId = sessionId;
	if (sesId.empty())
		return (NULL);
	for (vector<Session>::iterator it = _ses.begin(); it != _ses.end(); it++)
	{
		if (it->getId() == sesId)
			return (&(*it));
	}
	return (NULL);
}

User*	webserv::session_user_exist()
{
	string sesId = sessionId;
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

int		webserv::switch_theme(map<string, string> gotCookies)
{
	string	theme_value = "dark";
	User* found_user = session_user_exist();
	if (found_user)
	{
		if (found_user->toggleTheme() == 0)
			theme_value = "light";
		// cout << "User says: " << found_user->getTheme() << endl;
		found_user->save("Data/users/");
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
	// cout << "Cookie says: " << theme_value << endl;
	string	content = "Set-Cookie: ";
	content += "theme=" + theme_value;
	_cookie.push_back(content);
	return (200);
}

int webserv::handleLOGOUT(Request req)
{
	string sesId = sessionId;
	if (sesId.empty())
		return (204);
	User*	found = session_user_exist();
	if (!found)
		return (204);
	found->save("Data/users/");
	vector<Session>	new_ses;
	for (vector<Session>::iterator it = _ses.begin(); it != _ses.end(); it++)
	{
		if (it->getId() != sesId)
			new_ses.push_back(*it);
	}
	map<string, string>	cook = req.getCookies();
	_cookie.clear();
	for (map<string, string>::iterator it = cook.begin(); it != cook.end(); it++)
	{
		// cout << "Cookie: '" << it->first << "' = '" << it->second << "'" << endl;
		string	content = "Set-Cookie: ";
		content += it->first;
		content += "=";
		content += it->second;
		content += "; Max-Age=0; Path=/";
		_cookie.push_back(content);
		// cout << content << endl;
	}
	_location = "/";
	return (303);
}

int webserv::handleLOGIN(string _body)
{
	User usr(_body);
	(void)usr;

	if (session_user_exist())
		return (200);
	// _location = "Data/sys/scss.json";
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
	try
	{
		if (info["name"].get<string>() != usr.getName() || info["psw"].get<string>() != usr.getPsw())
		{
			redirect = "Data/sys/psw.json";
			return (200);
		}
	}
	catch (...)	{}
	User nusr(info);
	nusr.setRemember(usr.getRemember());
	nusr.save("Data/users/");

	redirect = "Data/sys/scss.json";
	_location = "Data/sys/scss.json";
	// redirect = "Data/Title.html";
	//_location = "/";
	// Create session and add to list
	for (size_t i = 0; i < _usr.size(); i++)
	{
		if (_usr[i] == nusr)
		{
			_usr[i].setRemember(nusr.getRemember());
			_ses.push_back(Session(&_usr[i]));
			string	content = "Set-Cookie: sessionId=";
			content += _ses.back().getId();
			content += "; Path=/";
			_cookie.push_back(content);
			return (302);
		}
	}
	// Fill info first
	_usr.push_back(nusr);
	_ses.push_back(Session(&_usr.back()));
	string	content = "Set-Cookie: sessionId=";
	content += _ses.back().getId();
	content += "; Path=/";
	_cookie.push_back(content);
	return (302);
}

int	webserv::handleSIGNUP(string filename, string path, string b)
{
	User name(b);
	if (chckName(name.getName()) == 1)
	{
		redirect = "Data/sys/inv_char.json";
 		return (200);
	}
	if (path.find("..") != std::string::npos)
 		return (403);
	filename += encodeming(name.getName());
	filename += ".json";
	if (access(filename.c_str(), F_OK) == 0)
	{
		redirect = "Data/sys/usr_taken.json";
		return (200);
	}
	if (name.save("Data/users"))
		return (500);
	redirect = "Data/sys/scss.json";
	//_location = "/";
	return (201);
}

int	webserv::handleSIGNOUT(Request req)
{
	string filename = "Data/users/";
	User*	usr = session_user_exist();
	filename += encodeming(usr->getName());
	filename += ".json";
	string mama = filename.substr(0, filename.find_last_of("/"));
	if (access(filename.c_str(), F_OK) != 0)
		return (404);
	if (access(mama.c_str(), W_OK) != 0 || access(mama.c_str(), X_OK) != 0)
		return (403);
	int code = handleLOGOUT(req);
	if (std::remove(filename.c_str()))
		return (500);
	return (code);
}
