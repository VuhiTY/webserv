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

int		webserv::switch_theme(map<string, string> gotCookies)
{
	string	theme_value = "dark";
	if (!gotCookies.empty())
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
	/*_cookie.push_back("Set-Cookie: ");
	_cookie.push_back("theme=" + theme_value);*/
	_cookie.push_back(content);
	User* found_user = session_user_exist();
	if (found_user)
	{
		found_user->toggleTheme();
		// cout << found_user->getTheme() << endl;
	}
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
	redirect = "Data/sys/scss.json";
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
		cout << "Cookie: '" << it->first << "' = '" << it->second << "'" << endl;
		string	content = "Set-Cookie: ";
		content += it->first;
		content += "=";
		content += it->second;
		content += "; Max-Age=0; Path=/";
		_cookie.push_back(content);
		cout << content << endl;
	}
	return (303);
}

int webserv::handleLOGIN(string _body)
{
	User usr(_body);
	(void)usr;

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
	// cout << info["name"].getStr() << "  :  " << usr.getName() << "\n" << info["psw"].getStr() << "  :  " << usr.getPsw() << "\n" << endl;
	if (info["name"].getStr() != usr.getName())
		return (401);

	if (info["psw"].getStr() != usr.getPsw())
		return (401);
	User nusr(info);
	nusr.setRemember(usr.getRemember());
	nusr.save("Data/users/");

	// redirect = "Data/Title.html";
	redirect = "Data/sys/scss.json";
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
			/*content = "Set-Cookie: userId=";
			content += encodeming(_usr[i].getId());
			content += "; Path=/";
			_cookie.push_back(content);*/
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
	/*content = "Set-Cookie: userId=";
	content += encodeming(_usr.back().getId());
	content += "; Path=/";
	_cookie.push_back(content);*/
	return (302);
}