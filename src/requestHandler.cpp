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
		return (-1);

	if (ext == ".py")
		return (2);

	else
		return (1);

	return (0);
}

// int	Request::handlePOSTlogin(string filename)
// {

// }

// int	Request::handlePOSTsignup(string filename)
// {
// 	filename += _path.substr(1, _path.size() - 1);
// 	filename += ".csv";
// 	std::ofstream new_file(filename.c_str(), std::ios::app);
// 	if (!new_file.is_open())
// 		return (500);
// 	if (_path.find("..") != std::string::npos)
//         return (403);
// 	return (201);
// }

int	Request::handlePOST()
{
	string	filename;
	if (_path[0] == '/')
		filename = "Data/database";
	else
		filename = "Data/database/";

	int		i = 0;
	// if (_path.find("login"))
	// {
	// 	return (handlePOSTlogin("Data/database"));
	// }
	// if (_path.find("signup"))
	// {
	// 	return (handlePOSTlogin("Data/database"));
	// }
	filename += _path.substr(1, _path.size() - 1);
	filename += ".csv";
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