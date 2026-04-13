#include "include.h"
#include "webserv.hpp"
#include "request.hpp"

pid_t Request::execPy(int socket, string path)
{
	int in_pipe[2];
	int out_pipe[2];

	cout << "FNLKDFLKDSMFLKDMFLDKMFDSLK = " << _body << endl;
	pipe(in_pipe);
	pipe(out_pipe);

	pid_t pid = fork();

	if (pid == 0)
	{
		// CHILD

		dup2(in_pipe[0], STDIN_FILENO);
		dup2(out_pipe[1], STDOUT_FILENO);

		close(in_pipe[1]);
		close(out_pipe[0]);

		char *argv[] = {
			(char*)"/usr/bin/python3",
			(char*)path.c_str(),
			NULL
		};

		stringstream ss;
		ss << _body.size();
		string cl = "CONTENT_LENGTH=" + ss.str();
		string pi = "PATH_INFO=" + path;

		char *envp[] = {
			(char*)"REQUEST_METHOD=POST",
			(char*)"CONTENT_TYPE=application/x-www-form-urlencoded",
			(char*)"SERVER_PROTOCOL=HTTP/1.1",
			(char*)pi.c_str(),
			(char*)cl.c_str(),
			NULL
		};

		execve(path.c_str(), argv, envp);
		exit(1);
	}
	else
	{
		// PARENT

		close(in_pipe[0]);
		close(out_pipe[1]);

		// 🔥 envoyer body
		write(in_pipe[1], _body.c_str(), _body.size());
		close(in_pipe[1]);

		// 🔥 lire réponse
		char buffer[4096];
		int n = read(out_pipe[0], buffer, sizeof(buffer));

		string output(buffer, n);

		cout << "n = " << buffer << endl;
		send(socket, output.c_str(), output.size(), 0);

		close(out_pipe[0]);
		waitpid(pid, NULL, 0);
	}

	return pid;
}

int webserv::handleGET(string path, string dir)
{
	string ext = getExtension(path);
	struct stat st;

	if (stat(dir.c_str(), &st) == 0 && S_ISDIR(st.st_mode))// NEED CHECKUP
	{
		int code = 200;
		if ((access(dir.c_str(), R_OK) != 0 || access(dir.c_str(), X_OK) != 0) || dir.find("../") != std::string::npos)
			return (403);
		if (dir[dir.size() - 1] != '/')
		{
			code = 301;
			dir += "/";
			_location = "/";
		}
		
		// path += "index.html";
		// if (access(path.c_str(), F_OK) != 0)
		// 	return (403);
		// cout << redirect << endl;
		// redirect = path;
		redirect = c[getSp()]["Home"].getStr();
		_dir = dir;
		return (code);
	}
	// checking if file exists or if file has no extension
	std::ifstream file(path.c_str());
	if (!file /*|| ext == "noext"*/)// if not, send 404
		return (404);

	if (ext == ".py")
		return (1);
	return (200);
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
		return 500;
	new_file.write(file_data.data(), file_data.size());
	new_file.close();
	return (0);
}

int handlePOSTmultipart(string type, string body, Request req, User* my_user)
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
			if (req.getPath() == "./Pfp" && my_user == NULL)
				return (0);
			else
				my_user->addToInfo("pfp", filename + extension);
		}
		if (print)
			cout << "--> '" << filename << "' + '" << extension << "'" << endl;

		//upload subrequest
		string	subbody = sub.substr(header_end + (4), sub.size() - (header_end + (4)));
		if (subbody.size() >= 2 && subbody.substr(subbody.size() - 2, 2) == "\r\n")
			subbody.erase(subbody.size() - 2, 2);
		if (subbody.empty())
			return (200);
		handlePOSTwrite(filename, extension, subbody);

		//repeat
		boundary_start = boundary_end;
		boundary_end = body.find(boundary, boundary_start + 1);
	}
	return (0);
}

int	webserv::handlePOST(Request req, bool red)
{
	bool print = false;
	User* my_user = session_user_exist();
	// if (req.code == 1)
	// 	return (200);
	if (print)
		req.printRequest();
	string type, fulltype, contentlength, bd(req.getBody());
	map<string, string>	gotHeads = req.getHeaders();
	stringstream ss;
	size_t	cl;
	contentlength = map_find(gotHeads, "Content-Length", "");
	ss << contentlength;
	ss >> cl;
	if (cl < bd.size())
		bd = bd.substr(0, cl);
	if (cl == 0)
		return (200);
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
		code = handlePOSTmultipart(fulltype, bd, req, my_user);
	else if (type == "application/x-www-form-urlencoded" || type == "text/plain")
		code = handlePOSTwrite("", ext, bd);

	// if (req.getPath() == "./Pfp")
	// {
	// 	_location = "./";
	// 	return (303);
	// }

	if (code != 0)
		return (code);// error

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

	// req.printRequest();
	// cout << endl << endl;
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
	// If location isn't found, default isn't found, Method isn't found, everything goes boom rn
	// All those problems should be fixed by check_default()
	map<string, ConfigC> location = c[getSp()]["Location"].getMap();

	string key = map_find_first(location, getExtension(_path), "default");
	key = map_find_first(location, _path.substr(1, _path.size()), key);
	ConfigC	method_list = location[key]["Method"];

	// cout << "location : " << key << endl;

	if (!handleMETHOD(method, method_list))
		return (500);

	// cout << "method approved" << endl;

	redirect = _path;// if path is more than one entry this is bad, fix it
	_location = _path;
	/*if (getExtension(_path) == "noext")
		redirect = "Data" + _path.substr(1, _path.size()) + ".html";*/
	map<string, ConfigC>::iterator it = location[key].getMap().find("redirect");
	bool red = false;
	if (it != location[key].getMap().end())
	{
		redirect = location[key]["redirect"].getStr();
		red = true;
	}

	// cout << "location '" << _location << "'" << endl;
	// cout << "Will get from '" << redirect << "'" << endl;
	if (method == "GET" || method == "HEAD")
		code = handleGET(redirect, _path);// onSend() << code << file(path);
	else if (method == "POST")
		code = handlePOST(req, red);// file(path) << req.body(); onSend() << code << file(redirect);
	else if (method == "DELETE")
		code = handleDELETE(redirect);// rm path.file; onSend() << code;
	else
		code = 405;
	// cout << redirect << endl;
	return (code);
}
