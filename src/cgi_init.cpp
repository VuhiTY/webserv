#include "cgi.hpp"
#include "webserv.hpp"

// ------------- CGI FUNCTIONS -------------

bool cgi::timeout()
{
	time_t now = std::time(NULL);

	if (std::difftime(now, _startTime) > _lifeTime)
		return (true);
	
	return (false);
}

int webserv::cgiCheck()
{
	vector<cgi>::iterator it = _cgi.begin();
	while (it != _cgi.end())
	{
		int ret = 0;
		int status = waitpid(it->getPid(), &ret, WNOHANG);
		if (status == it->getPid())
		{
			vector<Request>::iterator reqit = _req.begin();
			while (reqit != _req.end())
			{
				if (reqit->getSock().fd == it->getSock().fd)
					break;
				reqit++;
			}
			if (reqit != _req.end())
			{
				reqit->setCode(2);
				if (ret != 0)
				{
					reqit->setCode(500);
					reqit->killtmp();
				}
				reqit->getSock().events |= POLLOUT;
			}
			it = _cgi.erase(it);
			continue;
		}
		if (status == 0 && it->timeout())
		{
			kill(it->getPid(), SIGTERM);
			cout << "process " << it->getPid() << " has timed out" << endl;
			it = _cgi.erase(it);
			continue;
		}
		if (status == -1)
			cerr << "CGI monitoring failed (T_T)" << endl;
		it++;
	}
	return (0);
}

// ------------- GETTERS & SETTERS -------------

void cgi::setPid(pid_t pid)
{
	_pid = pid;
}

void cgi::setSock(pollfd sock)
{
	_sock = sock;
}

void cgi::setStart()
{
	_startTime = std::time(NULL);
}

pid_t cgi::getPid()
{
	return (_pid);
}

pollfd cgi::getSock()
{
	return (_sock);
}

time_t cgi::getStart()
{
	return (_startTime);
}

// ------------- CONSTRUCTOR -------------

cgi::cgi(pid_t pid, pollfd sock)
{
	_pid = pid;
	_sock = sock;
	_startTime = time(NULL);
	_lifeTime = CGI_LIFETIME;
}
