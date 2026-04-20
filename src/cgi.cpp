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
				reqit->getSock().events |= POLLOUT;
			}

			/*Request req(*it2);
			req.setCode(408);
			req.getSock().events |= POLLOUT;
			_req.push_back(req);

			it2->events |= POLLOUT;*/
			
			// start sending back normally
			/*if (req.getSentSize() == 0)
				req.setToSend(contentGen(file, c, retbody, req));
			//cout << "TO : " << m[isock].fd << "\n'" << req.getToSend().data() << "' -" << req.getToSend().size() << endl;
			int wr = send(m[isock].fd, req.getToSend().data(), req.getToSend().size(), 0);
			if (wr < 0)
				cerr << "write error" << endl;
			if (wr < static_cast<int>(req.getToSend().size()))
			{
				req.sizeSent(wr);
				req.getToSend().erase(0, req.getSentSize());
				return 1;
			}
			req.sizeSent(wr);
			return (0);*/
			it = _cgi.erase(it);
			continue;
		}
		if (status == 0 && it->timeout())
		{
			kill(it->getPid(), SIGTERM);
			it = _cgi.erase(it);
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
	return _pid;
}

pollfd cgi::getSock()
{
	return _sock;
}

time_t cgi::getStart()
{
	return _startTime;
}

// ------------- CONSTRUCTOR -------------

cgi::cgi(pid_t pid, pollfd sock)
{
	_pid = pid;
	_sock = sock;
	_startTime = time(NULL);
	_lifeTime = CGI_LIFETIME;
}
