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
		NULL	};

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

	if (path == "./")
		return (onSend(i));

	// checking if file exists or if file has no extension
	std::ifstream file(path.c_str());
	if (!file || ext == "noext")// if not, send 404
	{
		errno = 0;
		onSend(i, "Data/errors_html/404.html");
		return (1);
	}

	if (ext == ".py")
		return (execPy(i, path));

	else
		return (onSend(i, path));

	onSend(i);
	return (0);
}

int webserv::handlePOST_test_help(int& i)
{
	Request req = _req.front();
	string filename = "Data/database_ig";
	filename += req.getPath().substr(1, req.getPath().size() - 1);
	filename += ".csv";
	std::ofstream new_file(filename.c_str());
	cout << "\n\n " << req.getPath() << "\n\n\n\n" << filename << endl;
	string line = "hihhhhh\nahahsa\nkl,samsl\nama<<<<<<<<\n<<<<<<<<<<<<<\n<<<\n\n\n\n\nmskldmladmlsa";
	// while (std::getline(file, line)) // we'll need to update this to read the POST's body i think (okay maybe not)
	// {
	// 	std::size_t start = 0;
	// 	std::string humtest;
	// 	while ((start = line.find(s1, start)) != std::string::npos)
	// 	{
	// 		line = line.substr(0, start) + s2 + line.substr(start + s1.length());
	// 		start += s1.length();
	// 	}
		new_file << line << std::endl;
	// } 
	new_file.close();
	return (onSend(i), 0);
}

int webserv::handleDELETE(int& i)
{
	Request req = _req.front();
	string filename = "Data/database_ig";
	filename += req.getPath().substr(1, req.getPath().size() - 1);
	filename += ".csv";
	string mama = filename.substr(0, filename.find_last_of("/"));
	if (access(filename.c_str(), F_OK) != 0)
		return (onSend(i), 1); // 404 file not found
	if (access(mama.c_str(), W_OK) != 0 || access(mama.c_str(), X_OK) != 0)
		return (onSend(i), 1); // 403 forbidden
	if (std::remove(filename.c_str()))
		return (onSend(i), 1); // 500 Internal Server Error
	return (onSend(i), 0);
}

int webserv::handleRequests(int& i)
{
	if (_req.empty())
		return (1);

	Request req = _req.front();
	string method = req.getMethod();

	cout << method << ' ' << req.getPath() << ' ' << req.getHTTPVersion() << endl << endl;
	if (method == "GET")
		return handleGET(i);
	else if (method == "POST")
		return (handlePOST_test_help(i), 0);
	else if (method == "DELETE")
		return (handleDELETE(i), 0);
	else
		return (onSend(i), 1);
}
