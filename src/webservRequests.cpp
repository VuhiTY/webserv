#include "include.h"
#include "webserv.hpp"
#include "request.hpp"

int webserv::execPy(int& i, string path)
{
	pid_t pid = fork();
	
	if (pid == 0)
	{
		string script = "/usr/bin/python3 " + path;

		char *const argv[] = {
		const_cast<char*>("/usr/bin/python3"), // argv[0]
		const_cast<char*>(path.c_str()),      // argv[1]
		nullptr	};

		dup2(m[i].fd, STDOUT_FILENO);
		close(m[i].fd);
		execve("/usr/bin/python3", argv, NULL);
		strerror(errno);
		exit(1);
	}

	onDisconnect(i);
	return (0);
}

int webserv::handleGET(int& i)
{
	Request req = _req.front();
	string path = req.getPath();
	string ext = getExtension(path);

	req.printRequest();

	if (path == "/")
		return (onSend(i));

	path.insert(0, 1, '.');

	// checking if file exists or if file has no extension
	std::ifstream file(path);
	if (!file || ext == "noext")// if not, send 404
	{
		errno = 0;
		onSend(i, "Data/errors_html/404.html");
		return (1);
	}

	if (ext == ".py")
		return (execPy(i, path));

	else if (ext == ".html")
		return (onSend(i, path));
	
	else
		return (onSend(i, path));

	onSend(i);
	return (0);
}

int webserv::handleRequests(int& i)
{
	if (_req.empty())
		return (1);

	Request req = _req.front();
	string method = req.getMethod();

	if (method == "GET")
		return handleGET(i);
	// else if (method == "POST")
	// {

	// }
	// else if (method == "DELETE")
	// {

	// }
	else
		return (onSend(i), 1);
}
