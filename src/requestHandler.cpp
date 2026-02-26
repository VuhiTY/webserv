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

int	Request::handlePOST_test_help()
{
	/*if (_path == "./login")
		return (handleLOGIN());*/

	string filename = "Data/database";
	filename += _path.substr(1, _path.size() - 1);
	filename += ".csv";
	std::ofstream new_file(filename.c_str(), std::ios::app);
	if (!new_file.is_open())
		return (500);
	if (_path.find("..") != std::string::npos)
        return (403);
	new_file << _body << endl;
	new_file.close();
	return (201);
}

int Request::handleDELETE()
{
	string filename = "Data/database";
	filename += _path.substr(1, _path.size() - 1);
	filename += ".csv";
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
