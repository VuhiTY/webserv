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

int	Request::handlePOST_test_help()
{
	string filename = "Data/database_ig";
	filename += _path.substr(1, _path.size() - 1);
	filename += ".csv";
	std::ofstream new_file(filename.c_str(), std::ios::app);
	if (!new_file.is_open())
		return (500);
	if (_path.find("..") != std::string::npos)
        return 403;
	cout << _body << endl;
	new_file << _body << endl;
	new_file.close();
	return (0);
}

int Request::handleDELETE()
{
	string filename = "Data/database_ig";
	filename += _path.substr(1, _path.size() - 1);
	filename += ".csv";
	string mama = filename.substr(0, filename.find_last_of("/"));
	if (access(filename.c_str(), F_OK) != 0)
		return (1); // 404 file not found
	if (access(mama.c_str(), W_OK) != 0 || access(mama.c_str(), X_OK) != 0)
		return (1); // 403 forbidden
	if (std::remove(filename.c_str()))
		return (1); // 500 Internal Server Error
	return (0);
}