#include "include.h"
#include "webserv.hpp"
#include "request.hpp"

string abs_rel(string ogpath, string newpath)
{
	bool print = false;
	if (newpath.empty() || newpath == "./")
		return (ogpath);
	if (ogpath.empty())
		return (newpath);
	size_t starting_point = newpath.find('/');
	if (starting_point == string::npos)
	{
		if (print)
		{
			cout << "unexpected entry '" << newpath << "' -> '" << ogpath << "'" << endl;
		}
		return (ogpath);
	}
	if (starting_point == 0) // ABSOLUTE
	{
		if (print)
		{
			cout << "ABSOLUTE '" << ogpath << "' -> '" << newpath << "'" << endl;
		}
		return (newpath);
	} // RELATIVE
	string entry = newpath.substr(0, starting_point);
	if (entry == "..")
	{
		if (print)
			cout << "found a back in " << ogpath << " + " << newpath << endl;
		starting_point = newpath.find('/', starting_point + 1);
		if (starting_point == string::npos || starting_point == newpath.size() - 1)
			entry = newpath.erase(0, 1);// ../* -> ./*
		else
			entry = newpath.erase(0, 3);// ../ -> *
		if (entry != "./" && entry != "../")
			newpath = "./" + newpath;
		size_t toback = ogpath.find_last_of('/', ogpath.size() - 2);
		// "../" "../../" "../abc/"
		if (toback != string::npos)
			ogpath = ogpath.substr(0, toback + 1);
		if (print)
			cout << "relaunch with " << ogpath << " + " << newpath << endl;
		return (abs_rel(ogpath, newpath));
	}
	else if (entry != ".")
	{
		if (print)
		{
			cout << "unexpected entry '" << newpath << "' -> '" << ogpath << "'" << endl;
		}
		return (ogpath);
	}
	size_t ending_point = ogpath.find_last_of('/');
	size_t toerase = 1;													   // additon on file or unexpected string?
	if (ending_point != string::npos && ending_point == ogpath.size() - 1) // normal addition
		toerase = 2;
	newpath.erase(0, toerase);
	if (toerase == 2)
		newpath = ogpath + newpath;
	else if (toerase == 1 && ending_point != string::npos)
		newpath = ogpath.substr(0, ending_point) + newpath;
	if (print)
	{
		cout << "RELATIVE '" << ogpath << "' -> '" << newpath << "'" << endl;
	}
	return (newpath);
}

int webserv::handlePATH_cutting(map<string, ConfigC> location, string &_path, string &key)
{
	_settings = location[key];
	bool print = false;
	_location = _path;
	redirect = _path;
	string truepath = ".";
	size_t start = _path[0] == '.';
	size_t end = _path.find('/', start + 1);
	if (print)
		cout << C::rgb(0, 64, 255) << "Will start with\nlocation = '" << _location << "'\naddress = '" << redirect << "'" << C::e << endl;
	while (end != string::npos && end != _path.size() - 1)
	{
		string subpath = _path.substr(start, ++end - start);
		if (print)
			cout << C::r << "'" << subpath << "'" << C::rgb(0, 64, 255);
		key = map_find_first(location, subpath, key);
		bool changed = (key == subpath);
		if (changed && location[key].find("root"))
			subpath = location[key]["root"].getStr();
		else
			subpath = "." + subpath;
		if (changed)
			config_override(_settings, location[key]);
		truepath = abs_rel(truepath, subpath);

		start = end - 1;
		end = _path.find('/', start + 1);
	}
	string subpath = _path.substr(start, _path.size());
	key = map_find_first(location, getExtension(subpath), key);
	key = map_find_first(location, subpath, key);
	bool changed = (key == subpath || key == getExtension(subpath));
	_path = subpath;// last bit of path
	if (print)
		cout << C::r << "'" << subpath << "'" << C::rgb(0, 64, 255) << endl;
	bool red = (changed && location[key].find("redirect"));
	if (red)// redirect aren't protected from infinity
		_location = abs_rel(_location, location[key]["redirect"].getStr());
	if (changed && location[key].find("root"))
		subpath = location[key]["root"].getStr();
	else
		subpath = "." + subpath;
	if (changed)
		config_override(_settings, location[key]);
	truepath = abs_rel(truepath, subpath);

	size_t finder = truepath.find('/');
	if (finder == string::npos || finder > 1 || (finder == 1 && truepath[0] != '.'))
		truepath = "./" + truepath;
	else if (finder == 0)
		truepath = "." + truepath;
	redirect = truepath;
	if (print)
		cout << C::rgb(0, 64, 255) << "Ended with\nlocation = '" << _location << "'\nadress = '" << redirect << "'" << C::e << endl;
	return (red);
}

int webserv::handlePATH(Request req, int &retbody)
{
	int code = 0;
	string _path = req.getPath();
	string method = req.getMethod(); // Easy method
	if (method == "HEAD")
		retbody = false;

	// req.printRequest();
	// cout << "\n\n";
	map<string, ConfigC> location = c[getSp()]["Location"].getMap();
	string key = "default";
	bool red = handlePATH_cutting(location, _path, key);
	// hardcoded methods
	string creation;
	if (_settings.find("Cgi") && _settings["Cgi"].getNum() == true)
	{
		if (!handleMETHOD(method, _settings["Method"]))
			return (500);
		// cout << "CGI HIT with " << req.getBody().size() << "/" << req.getBuff().size() << endl;
		if (_settings.find("Cgi-Path") == true)
		{
			redirect = abs_rel(redirect, _settings["Cgi-Path"].getStr());
			size_t finder = redirect.find('/');
			if (finder == string::npos || finder > 1 || (finder == 1 && redirect[0] != '.'))
				redirect = "./" + redirect;
			else if (finder == 0)
				redirect = "." + redirect;
		}
		if (_settings.find("Cgi-Handla") == true)
			_cgi.push_back(cgi(req.execPy(m[isock].fd, redirect, _settings["Cgi-Handla"].getStr()), m[isock]));
		else
			_cgi.push_back(cgi(req.execPy(m[isock].fd, redirect, ""), m[isock]));
		return (1);
	}
	else if (_path == "/signup" && handleMETHOD(method, "POST"))
		return (handleSIGNUP("Data/users/", _path, req.getBody()));
	else if (_path == "/login" && handleMETHOD(method, "POST"))
		return (handleLOGIN(req.getBody()));
	else if (_path == "/logout" && handleMETHOD(method, "POST"))
		return (handleLOGOUT(req));
	else if (_path == "/theme-toggle" && handleMETHOD(method, "POST"))
		return (switch_theme(req.getCookies()));
	else if (_path == "/signout" && handleMETHOD(method, "DELETE"))
		return (handleSIGNOUT(req));
	else if (_path == "/Pfp")
    {
        if (method == "POST")
        {
            handleMETHOD(method, "POST");
            User* my_user = session_user_exist();
            if (my_user == NULL)
            {
                redirect = "Data/Login.html";
                _location = "/Login";
                return (handleGET(true));
            }
            if (!access(my_user->getPfp().c_str(), F_OK))
                std::remove(my_user->getPfp().c_str());
            _location = abs_rel(_location, "../");
            creation = "Data/users/pfp/" + my_user->getName();
            code = handlePOST(req, creation);
            if (!creation.empty() && my_user)
            {
                my_user->addToInfo("pfp", creation);
                my_user->save();
            }
            if (code >= 400)
                return (code); // error
            return (303);
        }
        else
        {
            User* my_user = session_user_exist();
            if (my_user == NULL)
            {
                redirect = "Data/Login.html";
                _location = "/Login";
                return (handleGET(true));
            }
            if (my_user->getPfp() != "" && !access(my_user->getPfp().c_str(), F_OK))
                redirect = my_user->getPfp();
            else
            {
                _location = abs_rel(_location, "../");
                red = true;
            }
            if (method == "DELETE")
            {
                handleMETHOD(method, "DELETE");
                if (my_user->delPfp() == 1)
                    return (200);
                my_user->save();
            }
        }
    }

	if (!handleMETHOD(method, _settings["Method"]))
		return (500);

	code = executeMETHOD(req, method, creation, red);
	return (code);
}

int webserv::handleMETHOD(string method, string expected)
{
	if (method != expected)
		throw ExInvalidConfig();
	return (1);
}

int webserv::handleMETHOD(string method, ConfigC expected)
{
	// ALL return 0 should be replaced by the fixed check_default()
	if (expected.getType() != ConfigC::ARR)
		return (0);
	for (vector<ConfigC>::iterator it = expected.getArr().begin(); it != expected.getArr().end(); it++)
	{
		if (it->getType() != ConfigC::STR)
			return (0);
		if (it->getStr() == method)
			return (1);
	}
	throw ExInvalidConfig();
	return (0);
}
