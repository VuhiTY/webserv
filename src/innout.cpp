#include "webserv.hpp"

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
			{
				cout << "User found: " << it->getUser()->getName() << endl;
				return (it->getUser());
			}
			return (NULL);
		}
	}
	return (NULL);
}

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

int webserv::handleLOGINnnn(string _body)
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
			return 8;
		}
	}
	// Fill info first
	_usr.push_back(usr);
	_ses.push_back(Session(&_usr.back()));
	_cookie.push_back(_ses.back().getSetC());
	_ses.back().upCookie(_cookie);

	return 8;
}