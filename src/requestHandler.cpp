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

int webserv::handleGET(Request req)
{
	string path = req.getPath();
	string ext = getExtension(path);

	if (path == "./" || path == "./home")
	{
		redirect = c[getSp()]["Home"].getStr();
		return (200);
	}

	// checking if file exists or if file has no extension
	std::ifstream file(path.c_str());
	if (!file || ext == "noext")// if not, send 404
		return (404);

	if (ext == ".py")
		return (1);
	return (200);
}

string	webserv::desencodeming(string s)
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

string	webserv::encodeming(string s)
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

int	webserv::chckName(string s)
{
	string	v("AaBbCcDdEeFfGgHhIiJjKkLlMmNnOoPpQqRrSsTtUuVvWwXxYyZz0123456789-_");
	for (size_t l = 0; l < s.size(); l++)
	{
		if (v.find(s[l]) == string::npos)
			return (1);
	}
	return (0);
}

int	webserv::handleSIGNUP(string filename, string path, string b)
{
	User name(b);
	if (chckName(name.getName()) == 1)
 		return (403); // replace by error if username contain incorrect chae
	if (path.find("..") != std::string::npos)
 		return (403);
	filename += encodeming(name.getName());
	// filename += path.substr(1, path.size() - 1); // replace by username!!!
	filename += ".json";
	if (access(filename.c_str(), F_OK) == 0)
	{
		redirect = "Data/sys/usr_taken.json";
		return (200);
	}
	std::ofstream new_file(filename.c_str());
	if (!new_file.is_open())
		return (500);
	new_file << "{" << endl;

	new_file << "\t\"uname\": \"" << name.getName() << "\"," << endl;
	new_file << "\t\"psw\": \"" << name.getPsw() << "\"," << endl;
	if (name.getRemember() == 1)
		new_file << "\t\"remember\": true" << endl; 
	else
		new_file << "\t\"remember\": false" << endl; // proobably change smt at some point

	new_file << "}" << endl;
	new_file.close();
	redirect = "Data/sys/scss.json";
	return (201);
}

int	webserv::handlePOST(Request req)
{
	string	_path = req.getPath();

	if (_path == "./signup")
		return (handleSIGNUP("Data/users/", _path, req.getBody()));
	else if (_path == "./login")
		return (handleLOGIN(req.getBody()));
	else if (_path == "./logout")
		return (handleLOGOUT(req));
	else if (_path == "./theme-toggle")
		return (switch_theme(req.getCookies()));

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

int webserv::handleDELETE(Request req)
{
	string	_path = req.getPath();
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
