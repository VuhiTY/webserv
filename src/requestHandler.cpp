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

	struct stat st;

	if (stat(path.c_str(), &st) == 0 && S_ISDIR(st.st_mode))// NEED CHECKUP
	{
		int code = 200;
		if ((access(path.c_str(), R_OK) != 0 || access(path.c_str(), X_OK) != 0) /
			path.find("../") != std::string::npos)
			return (403);
		if (path[path.size() - 1] != '/')
		{
			code = 301;
			path += "/";
		}
		path += "index.html";
		if (access(path.c_str(), F_OK) != 0)
			return (403);
		redirect = path;
		return (code);
	}
	// checking if file exists or if file has no extension
	std::ifstream file(path.c_str());
	if (!file || ext == "noext")// if not, send 404
		return (404);

	if (ext == ".py")
		return (1);
	return (200);
}

int	webserv::handlePOST(Request req, bool red)
{
	// cout << "\n\n\n'" << req.getPath() << "'\n\n\n" << endl;

	//req.printRequest();
	string type = "unknown";
	map<string, string>	gotHeads = req.getHeaders();
	if (!gotHeads.empty())
	{
		map<string, string>::iterator it = gotHeads.find("Content-Type");
		if (it != gotHeads.end())
			type = it->second;
	}// idk what to do with this yet

	string boundary = "";
	string key = "boundary=";
	size_t boundary_start = type.find(key);
	if (boundary_start != string::npos)
	{
		boundary_start += key.size();
		size_t boundary_end = type.find(";", boundary_start);
		if (boundary_end == string::npos)
			boundary_end = type.size();
		boundary = "--" + type.substr(boundary_start, boundary_end - boundary_start);
	}// finds the boundary for a multipart form data

	std::string body = req.getBody();
	//cout << body << endl;
	std::string file_data = body;

	// "noext";
	string filename;
	string ext = ".bin";// need a real detector
	if (!boundary.empty())
	{
		// find body.body
		// internal header extraction
		size_t header_end = body.find("\r\n\r\n");
		if (header_end == std::string::npos)
			return std::cout << "unexpected header end\n", 400;

		// internal header check for content-type, then filename
		string subheaders = body.substr(0, header_end);
		if (!subheaders.empty())
		{
			string target = "Content-Type:";// searching for Content-Type->filename->filename_extension
			size_t found_start = subheaders.find(target);
			if (found_start != string::npos)
			{
				size_t found_end = subheaders.find("\r\n", found_start);
				string found = subheaders.substr(found_start + 1 + target.size(), found_end - (found_start + 1 + target.size()));//may find dumb spaces without +1
				ext = creaExt(found);
				cout << "Content-Type " << found << " with extension -> " << ext << endl;
			}
			target = "Content-Disposition:";
			found_start = subheaders.find(target);
			if (found_start != string::npos)
			{
				size_t found_end = subheaders.find("\r\n", found_start);
				string found = subheaders.substr(found_start, found_end - found_start);
				target = "filename=\"";
				found_start = found.find(target);
				if (found_start != string::npos)
				{
					found_end = found.find("\"", found_start + target.size());
					if (found_end != string::npos)
					{
						filename = found.substr(found_start + target.size(), found_end - (found_start + target.size()));
						string found_ext = getExtension(filename);
						if (found_ext != "noext")
						{
							filename = filename.substr(0, filename.find(found_ext));
							ext = found_ext;
						}
						filename = "Data/database/" + filename;
						cout << "Content-Disposition filename -> " << filename << endl;
					}
				}
			}
		}

		// internal body extraction
		size_t data_start = header_end + 4;
		size_t data_end = body.find(boundary, data_start);
		if (data_end == std::string::npos)
			return std::cout << "unexpected data end\n", 400;
		if (data_end >= 2 && body.substr(data_end - 2, 2) == "\r\n")
			data_end -= 2;
		// extract body.body
		file_data = body.substr(data_start, data_end - data_start);
	}// extract internal header 1 vs internal body 1

	if (filename.empty())
	{
		ostringstream timestamp;
		timestamp << static_cast<unsigned>(time(0));
		filename = "Data/database/upload_" + timestamp.str();// generates a unique name for unnamed stuff
	}
	string path = filename + ext;
	int i = 1;
	while (!access(path.c_str(), F_OK))
	{
		path.clear();
		ostringstream num;
		num << "(" << i++ << ")";
		path = filename + num.str() + ext;
	}// if upload name already exist, adds a (copie++) and tries again

	std::ofstream new_file(path.c_str(), std::ios::binary);// always open in binary for safety
	if (!new_file.is_open())
		return 500;
	new_file.write(file_data.data(), file_data.size());
	new_file.close();

	if (red)// redirect or nah
		return (303);
	return (201);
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
	// cout << "action = " << _path << endl;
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
	else if (_path == "./signout" && handleMETHOD(method, "DELETE"))
		return (handleSIGNOUT(req));

	// assign default method_list, check for extension and assign, check for full path and assign
	// If localisation isn't found, default isn't found, Method isn't found, everything goes boom rn
	// All those problems should be fixed by check_default()
	map<string, ConfigC> localisation = c[getSp()]["Localisation"].getMap();
	string	key = "default";
	map<string, ConfigC>::iterator it = localisation.find(getExtension(_path));
	if (it != localisation.end())
		key = it->first;
	it = localisation.find(_path.substr(1, _path.size()));
	if (it != localisation.end())
		key = it->first;
	ConfigC	method_list = localisation[key]["Method"];

	// cout << "location : " << key << endl;

	if (!handleMETHOD(method, method_list))
		return (500);

	// cout << "method approved" << endl;

	redirect = _path;// if path is more than one entry this is bad, fix it
	if (getExtension(_path) == "noext")
		redirect = "Data" + _path.substr(1, _path.size()) + ".html";
	it = localisation[key].getMap().find("redirect");
	bool red = false;
	if (it != localisation[key].getMap().end())
	{
		redirect = localisation[key]["redirect"].getStr();
		red = true;
	}

	// cout << "Will get from '" << redirect << "'" << endl;
	if (method == "GET" || method == "HEAD")
		code = handleGET(redirect);// onSend() << code << file(path);
	else if (method == "POST")
		code = handlePOST(req, red);// file(path) << req.body(); onSend() << code << file(redirect);
	else if (method == "DELETE")
		code = handleDELETE(redirect);// rm path.file; onSend() << code;
	else
		code = 405;
	return (code);
}
