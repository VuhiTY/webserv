#include "include.h"
#include "webserv.hpp"
#include "request.hpp"

void Request::execPy(int socket, string path)
{
	pid_t pid = fork();

	if (pid == 0)
	{
		string script = "/usr/bin/python3 " + path;

		char *const argv[] = {
		const_cast<char*>("/usr/bin/python3"), // argv[0]
		const_cast<char*>(path.c_str()),      // argv[1]
		NULL	};

		dup2(socket, STDOUT_FILENO);
		execve("/usr/bin/python3", argv, NULL);
		strerror(errno);
		exit(1);
	}
}

int webserv::handleGET(string path)
{
	string ext = getExtension(path);

	// checking if file exists or if file has no extension
	std::ifstream file(path.c_str());
	if (!file || ext == "noext")// if not, send 404
		return (404);

	if (ext == ".py")
		return (1);
	return (200);
}

int	webserv::handlePOST(Request req)
{
	// string	_path = req.getPath();

	string	filename = "Data/database/upload_";
	string	path = filename;

	ostringstream timestamp;
	timestamp << static_cast<unsigned>(time(0));
	path += timestamp.str();
	string ext = ".txt";
	path += ext;
	int i = 1;
	while (!access(path.c_str(), F_OK))
	{
		path.clear();
		ostringstream num;
		num << "(" << i++ << ")";
		path = filename + timestamp.str() + num.str() + ext;
	}

	std::ofstream new_file(path.c_str());
	if (!new_file.is_open())
		return (500);
	new_file << req.getBody() << endl;
	new_file.close();

	redirect = c[getSp()]["Home"].getStr();
	map<string, string> hed = req.getHeaders();
	map<string, string>::iterator ref = hed.find("Referer");
	map<string, string>::iterator ori = hed.find("Origin");
	if (ref == hed.end() || ori == hed.end())
		return (201);
	size_t size = ori->second.size();
	redirect = "./" + ref->second.substr(size, -size + ref->second.find("\r", 0));
	while (static_cast<int>(redirect.find("%20")) != -1)
		redirect.replace(redirect.find("%20"), 3, " ");
	if (redirect == "./" || redirect == "./home" || redirect == ".//")
		redirect = c[getSp()]["Home"].getStr();
	return (303);
}

int webserv::handleDELETE(string _path)
{
	// string	_path = req.getPath();
	string filename = "Data/database/";
	filename += _path.substr(1, _path.size() - 1);
	filename += ".json";
	string mama = filename.substr(0, filename.find_last_of("/"));
	if (access(filename.c_str(), F_OK) != 0)
		return (404);
	if (access(mama.c_str(), W_OK) != 0 || access(mama.c_str(), X_OK) != 0)
		return (403);
	if (std::remove(filename.c_str()))
		return (500);
	return (200);
}

int		webserv::handleMETHOD(string method, string expected)
{
	if (method != expected)
		throw ExInvalidConfig();
	return (1);
}

int		webserv::handleMETHOD(string method, ConfigC expected)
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

int		webserv::handlePATH(Request req)
{
	int	code;

	string _path = req.getPath();
	// cout << _path << endl;
	string method = req.getMethod();// Easy method

	// strict paths/extensions
	// config paths/extensions
	// built  paths (from directory)
	// simple paths (from files)

	if (_path == "./signup" && handleMETHOD(method, "POST"))
		return (handleSIGNUP("Data/users/", _path, req.getBody()));
	else if (_path == "./login" && handleMETHOD(method, "POST"))
		return (handleLOGIN(req.getBody()));
	else if (_path == "./logout" && handleMETHOD(method, "POST"))
		return (handleLOGOUT(req));
	else if (_path == "./theme-toggle" && handleMETHOD(method, "POST"))
		return (switch_theme(req.getCookies()));

	// assign default method_list, check for extension and assign, check for full path and assign
	// If localisation isn't found, default isn't found, Method isn't found, everything goes boom rn
	// All those problems should be fixed by check_default()
	map<string, ConfigC> localisation = c[getSp()]["Localisation"].getMap();
	string	key = "default";
	map<string, ConfigC>::iterator it = localisation.find(getExtension(_path));
	if (it != localisation.end())
		key = it->first;
	it = localisation.find(_path);
	if (it != localisation.end())
		key = it->first;
	ConfigC	method_list = localisation[key]["Method"];

	cout << "location : " << key << endl;

	if (!handleMETHOD(method, method_list))
		return (500);

	cout << "method approved" << endl;

	redirect = _path;// Redirect will
	if (getExtension(_path) == "noext")
		redirect = "./Data" + _path.substr(1, _path.size()) + ".html";
	it = localisation[key].getMap().find("redirect");
	if (it != localisation[key].getMap().end())
		redirect = localisation[key]["redirect"].getStr();

	cout << "Will get from '" << redirect << "'" << endl;
	if (method == "GET" || method == "HEAD")
		code = handleGET(redirect);// onSend() << code << file(path);
	else if (method == "POST")
		code = handlePOST(req);// file(path) << req.body(); onSend() << code << file(redirect);
	else if (method == "DELETE")
		code = handleDELETE(redirect);// rm path.file; onSend() << code;
	else
		code = 405;
	return (code);
}
