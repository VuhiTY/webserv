#include "cgi.hpp"
#include "webserv.hpp"

// ------------- CGI FUNCTIONS -------------

bool cgi::timeout()
{
	time_t now = std::time(NULL);

	if (std::difftime(now, _startTime) > _lifeTime)
		return true;
	
	return false;
}

int webserv::cgiCheck()
{
	vector<cgi>::iterator it = _cgi.begin();
	while (it != _cgi.end())
	{
		int status = waitpid(it->getPid(), NULL, WNOHANG);
		if (status == it->getPid())
		{
			_cgi.erase(it);
			continue;
		}
		if (status == 0 && it->timeout())
		{
			kill(it->getPid(), SIGTERM);
			_cgi.erase(it);
			cout << "process " << it->getPid() << " has timed out" << endl;
			continue;
		}
		if (status == -1)
			cerr << "CGI monitoring failed (T_T)" << endl;
		it++;
	}
	return 0;
}

// ------------- GETTERS & SETTERS -------------

void cgi::setPid(pid_t pid)
{
	_pid = pid;
}

void cgi::setStart()
{
	_startTime = std::time(NULL);
}

pid_t cgi::getPid()
{
	return _pid;
}

time_t cgi::getStart()
{
	return _startTime;
}

// ------------- CONSTRUCTOR -------------

cgi::cgi(pid_t pid)
{
	_pid = pid;
	_startTime = time(NULL);
	_lifeTime = CGI_LIFETIME;
}
