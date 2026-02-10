#include "include.h"
#include "webserv.hpp"
#include "request.hpp"

int webserv::handleGET(int& i)
{
	Request req = _req.front();
	string path = req.getPath();
	string ext = getExtension(path);

	if (path == "/")
		return (onSend(i));

	path.insert(0, 1, '.');

	pid_t pid = fork();


	if (pid == 0)
	{
		if (ext == ".py")
		{
			string script = "/usr/bin/python3 " + path;

			char *const argv[] = {
            const_cast<char*>("/usr/bin/python3"),           // argv[0]
            const_cast<char*>(path.c_str()),      // argv[1]
            nullptr
        };

			cout << script << endl;
			dup2(m[i].fd, STDOUT_FILENO);
			execve("/usr/bin/python3", argv, NULL);
		}
		exit(0);
	}
	wait(0);
	cout << "yeee fuckin haaw" << endl;
	onDisconnect(i);
	return (0);
}

int webserv::handleRequests(int& i)
{
	if (_req.empty())
		return (onSend(i), 1);

	Request req = _req.front();
	string method = req.getMethod();

	if (method == "GET")
	{
		return handleGET(i);
	}
	// else if (method == "POST")
	// {

	// }
	// else if (method == "DELETE")
	// {

	// }
	else
		return (onSend(i), 1);
}