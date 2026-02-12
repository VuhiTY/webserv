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

