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
		redirect = c["default"]["Home"].getStr();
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

int	Request::handlePOSTsignup(string filename)
{
	if (_path.find("..") != std::string::npos)
        return (403);
	filename += _path.substr(1, _path.size() - 1); // replace by username!!!
	filename += ".json";
	if (access(filename.c_str(), F_OK) == 0)
		return (7); // replace by error if username is taken
	std::ofstream new_file(filename.c_str());
	if (!new_file.is_open())
		return (500);
	new_file << "{" << endl;
	for (int j = 0; j < 3; j++)	// replace 3 by the user stuff
	{
		if (j + 1 < 3)
			new_file << "\t\"" << filename << "\" : \"" << filename << "\"," << endl; // replace by key and value of user stuff
		else
			new_file << "\t\"" << filename << "\" : \"" << filename << "\"" << endl;
	}
	new_file << "}" << endl;
	new_file.close();
	return (201);
}

int	webserv::handlePOST(Request req)
{
	string	_path = req.getPath();

	if (_path == "./signup")
		return (req.handlePOSTsignup("Data/database"));
	else if (_path == "./login")
		return (handleLOGIN(req.getBody()));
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
		redirect = c["default"]["Home"].getStr();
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
