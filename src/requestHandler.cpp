#include "include.h"
#include "webserv.hpp"
#include "request.hpp"

pid_t Request::execPy(int socket, string path)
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

	return pid;
}

string	find_attribute(string list, string tofind)
{	
	bool print = false;
	if (print)
		cout << "try to extract '" << tofind << "' from :'" << list << "'" << endl; 
	if (list.empty())
		return ("");
	int	mode = 0;
	string	key;
	string	value;
	for (size_t i = 0; i < list.size(); i++)
	{
		if (std::isspace(list[i]))
			continue ;
		if (list[i] == ';')
		{
			if (tofind.empty() || key == tofind)
				break ;
			key.clear();
			value.clear();
			mode = 1;
		}
		else if (list[i] == '=')
			mode = 2;
		else
		{
			if (mode == 2)
				value.push_back(list[i]);
			else
				key.push_back(list[i]);
		}
	}
	bool kill_string = true;
	if (kill_string && !value.empty() && value.size() >= 2)
	{
		value.erase(value.size() - 1, 1);
		value.erase(0, 1);
	}
	string ret = value;
	if (tofind.empty())
		ret = key;
	if (print)
		cout << "extracted '" << ret << "'" << endl;
	return (ret);
}

int handlePOSTwrite(string filename, string ext, string file_data)
{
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
		return 0;
	new_file.write(file_data.data(), file_data.size());
	new_file.close();
	return (1);
}

int handlePOSTmultipart(string type, string body)
{
	bool print = false;
	if (type.empty() || body.empty())
		return (400);

	// finds the boundary for a multipart form data
	string key = "boundary=";
	size_t boundary_start = type.find(key);
	if (boundary_start == string::npos)
		return (401);
	boundary_start += key.size();
	size_t boundary_end = type.find(";", boundary_start);
	if (boundary_end == string::npos)
		boundary_end = type.size();
	if (boundary_end - boundary_start < 1)
		return (400);
	string boundary = "--" + type.substr(boundary_start, boundary_end - boundary_start);
	if (print)
		cout << "'" << boundary << "'" << endl;

	// read through all subrequests
	boundary_start = body.find(boundary);
	size_t boundary_last = body.find(boundary + "--", boundary_start + 1);
	if (boundary_start == string::npos || boundary_last == string::npos)
		return (400);
	boundary_end = body.find(boundary, boundary_start + 1);
	int wrote = 0;
	while (boundary_end != string::npos)
	{
		// extract subrequest headers
		if (print)
			cout << "SUBREQUEST" << endl;
		string	sub = body.substr(boundary_start + boundary.size(), boundary_end - (boundary_start + boundary.size()));
		size_t	header_end = sub.find("\r\n\r\n");
		if (header_end == string::npos)
			continue ;
		string	subheader = sub.substr(0, header_end);
		if (subheader.size() >= 2 && subheader.substr(0, 2) == "\r\n")
			subheader.erase(0, 2);
		map<string, string> headers;
		string	key;
		int	mode = 0;
		for (size_t i = 0; i < subheader.size(); i++)
		{
			if (i + 1 < subheader.size() && subheader[i] == '\r' && subheader[i + 1] == '\n')
			{
				if (print && !key.empty())
					cout << "'" << key << "' : '" << headers[key] << "'" << endl;
				mode = 0;
				key.clear();
				i++;
			}
			if (subheader[i] == ':')
				mode = 1;
			if (subheader[i] == ':' || std::isspace(subheader[i]))
				continue ;
			if (!mode)
				key.push_back(subheader[i]);
			else if (!key.empty())
				headers[key].push_back(subheader[i]);
		}

		//parse subrequest headers -> filename + extension
		string filename;
		string extension = creaExt(headers["Content-Type"]);// default to .bin
		string holder = headers["Content-Disposition"];
		if (!holder.empty())
		{
			filename = find_attribute(holder, "filename");
			string found_ext = getExtension(filename);
			if (found_ext != "noext")
			{
				filename = filename.substr(0, filename.find(found_ext));
				extension = found_ext;
			}
			if (!filename.empty())
				filename = "Data/database/" + filename;
		}
		if (print)
			cout << "--> '" << filename << "' + '" << extension << "'" << endl;

		//upload subrequest
		string	subbody = sub.substr(header_end + (4), sub.size() - (header_end + (4)));
		if (subbody.size() >= 2 && subbody.substr(subbody.size() - 2, 2) == "\r\n")
			subbody.erase(subbody.size() - 2, 2);
		if (!subbody.empty() && handlePOSTwrite(filename, extension, subbody))
			wrote = 1;

		//repeat
		boundary_start = boundary_end;
		boundary_end = body.find(boundary, boundary_start + 1);
	}
	return (200 + wrote);
}

int	webserv::handlePOST(Request req, bool red)
{
	bool print = false;
	if (print)
		req.printRequest();
	string type, fulltype;
	map<string, string>	gotHeads = req.getHeaders();
	fulltype = map_find(gotHeads, "Content-Type", "");
	if (fulltype.empty())
		return (415);
	type = find_attribute(fulltype, "");
	// handle special types -> multipart/form-data -> application/x-www-form-urlencoded -> creaExt(type)

	string ext = creaExt(type);// default to .bin
	if (print)
		cout << "type found -> '" << type << "' -> " << ext << endl;
	int code = 415;// default to unsupported media type
	if (type == "multipart/form-data")
		code = handlePOSTmultipart(fulltype, req.getBody());
	else if (type == "application/x-www-form-urlencoded" || type == "text/plain")
		code = handlePOSTwrite("", ext, req.getBody());

	if (code >= 400)
		return (code);// error

	redirect = "Data/based.html";//harcoded to not conflict with listing
	//_location = "./";
	return (code);
	red = true;
	if (red)// redirect or nah
		return (303);
	return (code);
}

static string	abs_rel(string ogpath, string newpath)
{
	bool print = true;
	if (newpath.empty())
		return (ogpath);
	if (ogpath.empty())
		return (newpath);
	size_t starting_point = newpath.find('/');
	if (starting_point == string::npos)
	{
		if (print) { cout << "unexpected entry '" << newpath << "' -> '" << ogpath << "'" << endl; }
		return (ogpath);
	}
	if (starting_point == 0)// ABSOLUTE
	{
		if (print) { cout << "ABSOLUTE '" << ogpath << "' -> '" << newpath << "'" << endl; }
		return (newpath);
	}
	else
	{
		string entry = newpath.substr(0, starting_point);
		if (entry == ".")// RELATIVE
		{
			size_t ending_point = ogpath.find_last_of('/');
			if (ending_point != string::npos && ending_point == ogpath.size() - 1)// normal addition
			{
				newpath.erase(0, 2);
				newpath = ogpath + newpath;
				if (print) { cout << "RELATIVE '" << ogpath << "' -> '" << newpath << "'" << endl; }
				return (newpath);
			}
			else // additon on file or unexpected string?
			{
				newpath.erase(0, 1);
				if (ending_point != string::npos)
					newpath = ogpath.substr(0, ending_point) + newpath;
				// newpath = ogpath + newpath;
				if (print) { cout << "RELATIVE '" << ogpath << "' -> '" << newpath << "'" << endl; }
				return (newpath);
			}
		}
		else
		{
			if (print) { cout << "unexpected entry '" << newpath << "' -> '" << ogpath << "'" << endl; }
			return (ogpath);
		}
	}
}

int webserv::handleGET(string path, string dir, string index, int red)
{
	string ext = getExtension(path);
	struct stat st;

	bool listing = true;
	if (listing && stat(path.c_str(), &st) == 0 && S_ISDIR(st.st_mode))// NEED CHECKUP
	{
		cout << "GET found a dir" << endl;
		// int code = 200;
		if ((access(path.c_str(), R_OK) != 0 || access(path.c_str(), X_OK) != 0) || path.find("../") != std::string::npos)
			return (403);
		/*if (dir[dir.size() - 1] != '/')
		{
			code = 301;
			dir += "/";
			_location = "/";
		}*/
		// path += "index.html";
		// if (access(path.c_str(), F_OK) != 0)
		// 	return (403);
		// cout << redirect << endl;
		// redirect = path;
		_dir = path;
		path = abs_rel(dir, index);
		size_t finder = path.find('/');
		if (finder == string::npos || finder > 1 || (finder == 1 && path[0] != '.'))
			path = "./" + path;
		else if (finder == 0)
			path = "." + path;
		// redirect = dir + index;
		redirect = path;
		cout << "Dir will open '" << _dir << "'\nredirect will open '" << path << "'" << endl;
		// _dir = dir;
	}
	// checking if file exists or if file has no extension
	if (stat(path.c_str(), &st) == 0 && S_ISDIR(st.st_mode))
		return (403);
	std::ifstream file(path.c_str());
	if (!file /*|| ext == "noext"*/)// if not, send 404
		return (404);

	if (ext == ".py")
		return (1);
	if (red)
		return (301);
	return (200);
}

int webserv::handleDELETE(string _path)
{
	cout << "Attempt DELETE '" << _path << "'" << endl;
	// string	_path = req.getPath();
	string safety = "Data/database";
	string filename = _path;
	string mama = filename.substr(0, filename.find_last_of("/"));
	if (mama.find(safety) == string::npos || filename.find_last_of("/") == filename.size() - 1)
		return (401);// Block non database deletions and directory deletions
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

int		webserv::handlePATH_cutting(map<string, ConfigC> location, string _path, string& key)
{
	string uri = _path;
	string retpath = _path;
	string truepath = ".";
	// string key = "default";
	size_t start = _path[0] == '.';
	size_t end = _path.find('/', start + 1);
	cout << C::rgb(0, 64, 255);
	cout << "Will start with\nlocation = '" << uri <<"'\nadress = '" << retpath << "'" << endl;
	while (end != string::npos && end != _path.size() - 1)
	{
		string subpath = _path.substr(start, ++end - start);
		key = map_find_first(location, subpath, key);
		if (key == subpath && location[key].find("root"))
			subpath = location[key]["root"].getStr();
		else
			subpath = "." + subpath;
		cout << "'" << subpath;
		truepath = abs_rel(truepath, subpath);
		start = end - 1;
		end = _path.find('/', start + 1);
	}
	string subpath = _path.substr(start, _path.size());
	cout << "'" << subpath << "'" << C::e << endl;
	key = map_find_first(location, getExtension(subpath), key);
	key = map_find_first(location, subpath, key);
	bool red = location[key].find("redirect");
	if (key == subpath && red)
	{
		truepath = abs_rel(truepath, location[key]["redirect"].getStr());
		handlePATH_cutting(location, truepath, key);
		return (1);
	}
	if (key == subpath && location[key].find("root"))
		subpath = location[key]["root"].getStr();
	else
		subpath = "." + subpath;
	truepath = abs_rel(truepath, subpath);
	size_t finder = truepath.find('/');
	if (finder == string::npos || finder > 1 || (finder == 1 && truepath[0] != '.'))
		truepath = "./" + truepath;
	else if (finder == 0)
		truepath = "." + truepath;
	retpath = truepath;
	cout << C::rgb(0, 64, 255);
	cout << "Ended with\nlocation = '" << uri <<"'\nadress = '" << retpath << "'" << endl;
	cout << C::e;
	_location = uri;
	redirect = retpath;
	return (0);
}

int		webserv::handlePATH(Request req, int& retbody)
{
	int	code = 0;
	string _path = req.getPath();
	/*if (_path.size() > 2 && _path[_path.size() - 1] == '/')// /dir/ -> /dir
		_path.erase(_path.size() - 1, 1);*/
	string method = req.getMethod();// Easy method
	if (method == "HEAD")
		retbody = false;

	//hardcoded methods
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

	// Should affine parameters with each path section
	// _location == fake url (untouched)
	// redirect == true path with all sections replaced
	_location = _path;
	redirect = _path;
	map<string, ConfigC> location = c[getSp()]["Location"].getMap();
	string key = "default";
	bool red = handlePATH_cutting(location, _path, key);
	if (location[key].find("Cgi") && location[key]["Cgi"].getNum())
        code = 1;
	ConfigC	method_list = location[key]["Method"];

	// cout << "FOUND IN CONFIG : " << key << endl;

	if (!handleMETHOD(method, method_list))
		return (500);

	// bool red = false;
	/*_location = "/Home";
	string truepath = "./Data/based.html";
	redirect = truepath;
	string subpath = "";*/
	/*bool red = location[key].find("redirect");
	if (red)
		redirect = location[key]["redirect"].getStr();*/
	string index;
	if (location[key].find("index"))
		index = location[key]["index"].getStr();

	cout << C::y << "location '" << _location << "'" << endl;
	cout << "Will get from '" << redirect << " + " << index << "'" << C::e << endl;
	if (code == 1 && method == "POST")
    {
        // cout << "'" << redirect << "' '" << truepath << "'" << endl;
        redirect = location[key]["Cgi-Path"].getStr();
        return (code);
    }
	if (method == "GET" || method == "HEAD")
		code = handleGET(redirect, redirect, index, red);// onSend() << code << file(path);
	else if (method == "POST")
		code = handlePOST(req, red);// file(path) << req.body(); onSend() << code << file(redirect);
	else if (method == "DELETE")
		code = handleDELETE(redirect);// rm path.file; onSend() << code;
	else
		code = 405;
	return (code);
}
