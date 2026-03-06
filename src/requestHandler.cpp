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

int Request::handleGET()
{
	string ext = getExtension(_path);

	if (_path == "./")
		return (0);

	// checking if file exists or if file has no extension
	std::ifstream file(_path.c_str());
	if (!file || ext == "noext")// if not, send 404
		return (404);

	if (ext == ".py")
		return (1);

	else
		return (200);

	return (0);
}

static string	desencodeming(string s)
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

static string	encodeming(string s)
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

int	webserv::handlePOSTsignup(string filename, string path, string b)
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
		return (7);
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
	return (201);
}

int	Request::handlePOST()
{
	string	filename;
	if (_path[0] == '/')
		filename = "Data/database";
	else
		filename = "Data/database/";
	cout << "-------------------" << endl << _body << endl << "______________________________" << endl << _body.size() << endl;
	// if (_path == "./")
	// 	return (400);
	int		i = 0;
	filename += _path.substr(1, _path.size() - 1);
	filename += ".json";
	if (access(filename.c_str(), F_OK))
		i = 1;
	std::ofstream new_file(filename.c_str(), std::ios::app);
	if (!new_file.is_open())
		return (500);
	if (_path.find("..") != std::string::npos)
        return (403);
	new_file << _body << endl;
	new_file.close();
	if (i == 0)
		return (201);
	return (200);
}

int Request::handleDELETE()
{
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

/*int Request::handleLOGIN()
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

	// Create session and add to list
	for (int i = 0; i < _usr.size(); i++)
	{
		if (_usr[i] == usr)
		{
			_usr[i].setRemember(usr.getRemember());
			// Link to session
			return 200;
		}
	}
	// Fill info first
	_usr.push_back(usr);
	// Link to session

	return 200;
}*/
