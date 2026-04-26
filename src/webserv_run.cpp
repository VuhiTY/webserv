#include "../inc/webserv.hpp"// RAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAh (???)

int	webserv::onConnect(int& s) //adds new socket to master[]
{
	int ns = 1;
	while (ns >= 0) //handles every connection in one go
	{
		ns = accept(s, NULL, NULL);
		if (ns < 0)
		{
			if (errno != EWOULDBLOCK)
				cout << "Invalid connection: " << errno << endl;
			break ;
		}
		// fcntl(ns, F_SETFL, fcntl(ns, F_GETFL) | O_NONBLOCK); //makes socket non blocking
		pollfd add;
		add.fd = ns;
		add.events = POLLIN;
		add.revents = 0;
		m.push_back(add);
	}
	return (0);
}

int	webserv::onDisconnect() //remove socket from master[]
{

	// cout << "Disconnected " << m[isock].fd << endl; //ERROR NOT TRIGGERED
	map<int, time_t>::iterator check = _timeout.find(m[isock].fd);
	if (check != _timeout.end())
		_timeout.erase(check);
	close(m[isock].fd);
	vector<pollfd>	n;
	vector<int>		ni;
	for (int k = 0; k < (int)m.size(); k++)
	{
		if (isock != k)
			n.push_back(m[k]);
	}
	isock--;
	m = n;
	return (0);
}

void webserv::timeout()
{
	//return ;
    time_t now = std::time(NULL);
    map<int, time_t>::iterator it = _timeout.begin();
    while (it != _timeout.end())
    {
        if (now - it->second <= FD_TIMEOUT)
        {
            ++it;
            continue;
        }
        int fd = it->first;
        // Vérifie si ce fd a déjà une Request active → skip (fix faux positifs keep-alive CGI)
        bool already_handled = false;
        for (vector<Request>::iterator reqit = _req.begin(); reqit != _req.end(); ++reqit)
        {
            if (reqit->getSock().fd == fd)
            {
                already_handled = true;
                break;
            }
        }
        if (!already_handled)
        {
            for (vector<pollfd>::iterator it2 = m.begin(); it2 != m.end(); ++it2)
            {
                if (it2->fd == fd)
                {
                    Request req(*it2);
                    req.setCode(408);
                    req.getSock().events |= POLLOUT;
                    _req.push_back(req);
                    it2->events |= POLLOUT;
                    break;
                }
            }
        }

        ++it;
    }
}

int webserv::run_error_handling(short ev)
{
    if (ev == 0) //not me
        return (1);
    if (ev & (POLLERR | POLLNVAL))
    {
        cerr << "revents failed in run" << endl;
        return (2);
    }
    if (ev & POLLHUP)
    {
        onDisconnect();
        return (1);
    }
    return (0);
}

int webserv::run_execution()
{
	int co = false; //new connection?
	for (vector<int>::iterator it = sl.begin(); it != sl.end(); it++)
	{
		if (m[isock].fd == *it) //new connection
		{
			co = true;
			onConnect(*it);
		}
	}
	if (co == false) //receive msg
	{
		bool newreq = false;
		vector<Request>::iterator it;
		for (it = _req.begin(); it != _req.end(); it++)
		{
			if (it->getSock().fd == m[isock].fd)
				break;
		}
		if (it == _req.end())
		{
			_req.push_back(Request(m[isock]));
			it = _req.end();
			it--;
		}

		if (!(it->getSock().events & POLLOUT))
		{
			if (!it->isComplete())
			{
				newreq = true;
				onReceive(*it);
			}
			if (it->isComplete())
			{
				m[isock].events |= POLLOUT;
				it->getSock().events |= POLLOUT;
			}
		}
		if (newreq == false && (it->getSock().events & POLLOUT) && handleRequests(*it) == 0)
		{
			if (m[isock].events & POLLOUT)
				m[isock].events -= POLLOUT; // removing POLLOUT so poll doesnt loop on this socket anymore
			if (it->getSock().events & POLLOUT)
				it->getSock().events -= POLLOUT;
			if (it->getHeaders().find("Connection") != it->getHeaders().end())
			{
				if (it->getHeaders().find("Connection")->second == "close")
					onDisconnect();
			}
			else if (it->getCode() == 408)
				onDisconnect();
			else
				_timeout[it->getSock().fd] = std::time(NULL); // setting time of request completion for timeout
			_req.erase(it);
			return 0;
		}
	}
	return 0;
}

int webserv::run()
{
	char buffer[10];
	ssize_t n = 0;
	errno = 0;
	int cw = 0; //clients waiting
	while (1) //beautiful server
	{
		cw = poll(m.data(), m.size(), (FD_TIMEOUT * 1000)); //time is 1min but default should be in config
		if (cw < 0)
			return (cerr << "Poll failed" << endl, 1);
		if (cw == 0)
		{
			timeout();
			continue ;
		}
		for (isock = 0; isock < (int)m.size(); isock++) //check errors in pollfds
		{
			if (m[isock].fd == 0 && (m[isock].revents & POLLIN))
			{
				n = read(0, buffer, sizeof(buffer) - 1);
				if (n > 0)
				{
					buffer[n] = '\0';
					if (n == 2 && buffer[0] == 'a' && buffer[1] == '\n')
					{
						cout << "Stopping server..." << endl;
						return (0);
					}
				}
				continue ;
			}
			if (!_cgi.empty())
				cgiCheck();
			int st = run_error_handling(m[isock].revents);
            if (st == 2)
                return (1);
            if (st == 1 || run_execution() == 1)
                continue;
		//	timeout();
		}
		timeout();
	}
	return (0);
}
