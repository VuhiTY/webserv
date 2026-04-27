#include "include.h"
#include "webserv.hpp"
#include "request.hpp"

static void	freeCharArray(char** arr)
{
    for (size_t i = 0; arr[i] != NULL; i++)
        delete[] arr[i];
    delete[] arr;
}

static char	*toEnv(string s1, string s2, bool handla)
{
	for (size_t l = 0; l < s1.size(); l++)
	{
		if (s1[l] == '-')
			s1[l] = '_';
		if (isalpha(s1[l]))
			s1[l] = toupper(s1[l]);
	}
	string s;
	if (handla == true)
		s = "HTTP_" + s1 + "=" + s2;
	else
		s = s1 + "=" + s2;
    char *result = new char[s.size() + 1];
    std::strcpy(result, s.c_str());
    return result;
}

char	**Request::envpmaker(string retpath, bool handla)
{
	(void)handla;
	char **arr;
	if (handla == true)
		arr = new char*[_headers.size() + 8];
	else
		arr = new char*[_headers.size() + 5];
	size_t l = 0;
	for (std::map<std::string, std::string>::iterator it = _headers.begin(); it != _headers.end(); it++)
	{
		arr[l] = toEnv(it->first, it->second, true);
		l++;
	}
	if (handla == true)
	{
		arr[l++] = toEnv("SCRIPT_FILENAME", retpath, handla);
		arr[l++] = toEnv("SCRIPT_NAME", getPath(), handla);
		arr[l++] = toEnv("REDIRECT_STATUS", "200", handla);
	}
	arr[l++] = toEnv("REQUEST_METHOD", getMethod(), handla);
	arr[l++] = toEnv("QUERY_STRING", "", handla);
	arr[l++] = toEnv("PATH_INFO", getPath(), handla);
	arr[l++] = toEnv("SERVER_PROTOCOL", getHTTPVersion(), handla);
	arr[l++] = NULL;
	return (arr);
}

pid_t	Request::execPy(int socket, string& retpath, string handla)
{
	(void)socket;
	int fd_out = 1;
	string path = retpath;
	string tempfile = "tempo.bin";
	retpath = tempfile;
	int in_pipe[2];
	if (_fd > 1)
	{
		cout << "used tempbody0" << endl;
		in_pipe[0] = getFd();
		in_pipe[1] = -1;
	}
	else
		pipe(in_pipe);

	pid_t pid = fork();
	if (pid == 0)
	{
		std::string().swap(_body);
		fd_out = open(tempfile.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
		dup2(in_pipe[0], STDIN_FILENO);
		dup2(fd_out, STDOUT_FILENO);
		close(fd_out);
		if (in_pipe[1] > 1)
			close(in_pipe[1]);
		char **envp = envpmaker(path, handla != "");
		if (handla != "")
		{
			char *argv[] = {
				(char*)handla.c_str(),
				(char*)path.c_str(),
				NULL
			};
			execve(handla.c_str(), argv, envp);
		}
		else
		{
			char *argv[] = {
				(char*)path.c_str(),
				NULL
			};
			execve(path.c_str(), argv, envp);
		}
		std::cerr << strerror(errno) << std::endl;
		freeCharArray(envp);
		exit(1);
	}
	else
	{
		close(in_pipe[0]);
		if (in_pipe[1] > 1)
		{
			write(in_pipe[1], _body.c_str(), _body.size());
			std::string().swap(_body);
			close(in_pipe[1]);
		}
	}

	return pid;
}
