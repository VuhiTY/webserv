#include "../inc/webserv.hpp"

string webserv::getSp()
{
	int fd = m[isock].fd;
	sockaddr_in addr;
	socklen_t len = sizeof(addr);

	if (getsockname(fd, (sockaddr*)&addr, &len) == -1)
		return NULL;

	int port = ntohs(addr.sin_port);
	ostringstream oss;
	oss << port;
	return (oss.str());
}

static int l = -1;

int webserv::handleRequestsCgi(Request& req)
{
	bool print = false;
	string content;
	if (req.getSentSize() == 0)
		req.setFdout(open(req.getIdout().c_str(), O_RDONLY));
	cgiRead(req, content);
	if (req.getSentSize() == 0)
	{
		l++;
		if (_settings.find("Cgi-Code"))
		{
			if (_settings["Cgi-Code"].getNum() == true)
				content.insert(0, "HTTP/1.1 200 OK\r\n");
		}
		string target = "Status:";
		size_t found = content.find(target);
		if (found != string::npos)
			content.replace(found, target.size(), req.getHTTPVersion());
		target = "\r\n\r\n";
		found = content.find(target);
		if (found != string::npos)
		{
			ostringstream    oss;
			if (req.isCgiComplete() == true)
				oss << "Content-Length: " << content.size() - (found + target.size()) << "\r\n";
			else
			{
				oss << "Transfer-Encoding: chunked\r\n";
				std::stringstream ss;
				ss << std::hex << (content.size() - (found + target.size()));
				ss << "\r\n";
				content.insert(found + target.size(), ss.str());
				content += "\r\n";
			}
			if (print)
				cout << C::g << "cgi sendback = " << oss.str() << C::e;
			content.insert(found + 2, oss.str());
		}
		// Convert to string
	}
	else
	{
		std::stringstream ss;
		ss << std::hex << content.size();
		ss << "\r\n";
		content.insert(0, ss.str());
		content += "\r\n";
		if (req.isCgiComplete() == true)
			content += "0\r\n\r\n";
	}
	req.setToSend(req.getToSend() + content);
	
	// cout << "TO : " << m[isock].fd << "\n'" << req.getToSend().data() << "' -" << req.getToSend().size() << endl;
	int wr = send(m[isock].fd, req.getToSend().data(), req.getToSend().size(), 0);
	if (wr < 0)
		cerr << "write error" << endl;
	if (req.getSentSize() == 0 && print)
		cout << C::b << "again " << wr << "/" << req.getToSend().size() << C::rgb(147, 255, 255) << " (" << l << ")\n" << C::e << endl;
	if (req.isCgiComplete() == false/*wr < static_cast<int>(req.getToSend().size())*/) // change bool
	{
		req.sizeSent(wr);
		req.getToSend().erase(0, req.getSentSize());
		return (1);
	}
	req.killtmp();
	req.sizeSent(wr);
	return (0);
}

int webserv::handleRequestsCode(Request& req, int retbody)
{
	if (req.getCode() == 1)
		return (1);
	if (req.getCode() == 2)
		return (handleRequestsCgi(req));
	req.killtmp();
	if (req.getCode() >= 400)
		return (onSendErr(retbody, req));
	else if (req.getCode() >= 200)
		return (onSend(redirect, retbody, req));
	else
	{
		req.setCode(500);
		return (onSendErr(retbody, req));
	}
}

int webserv::handleRequests(Request& req)
{
	_cookie.clear();// Reset cookies
	sessionId.clear();
	int retbody = true;
	sessionId = map_find(req.getCookies(), "sessionId", "");
	if (!session_user_exist() && !req.getCookies().empty())
	{
		map<string, string>	cook = req.getCookies();
		for (map<string, string>::iterator it = cook.begin(); it != cook.end(); it++)
		{
			if (it->first == "theme")
				continue ;
			string	content = "Set-Cookie: ";
			content += it->first;
			content += "=";
			content += it->second;
			content += "; Max-Age=0; Path=/";
			_cookie.push_back(content);
		}
	}// clears non-theme cookies upon respawn
	if (req.getCode() == 0)
	{
		try
		{
			req.setCode(req.isvalid());
			if (req.getCode() != 0)
				cout << "invalid request?" << endl;
			if (req.getCode() == 0)
				req.setCode(handlePATH(req, retbody));
		}
		catch (...)
		{
			req.setCode(405);
		}
	}
	//cout << C::y << "Execution of method returned '" << redirect << "' : " << req.getCode() << C::e << endl;
	return (handleRequestsCode(req, retbody));
}

int webserv::onReceive(Request& req) // read message and put it into request
{
	char buffer[16384];

	int len = recv(m[isock].fd, buffer, sizeof(buffer), 0);
	if (len < 0)
			return 1;
	if (len == 0)
		onDisconnect();
	req.getBuff().append(buffer, len);

	if (req.getHeaderEnd() == string::npos)
	{
		req.setHeaderEnd(req.getBuff().find("\r\n\r\n"));
		if (req.getHeaderEnd() != string::npos)
			req.HTTParse();// parse headers pls
	}
	size_t headerEnd = req.getHeaderEnd();
	if (headerEnd != string::npos)// Header is complete, parse body progressively
	{
		if (req.getBodySize() != string::npos && req.getBodySize() == 0)
			return (req.complete(), 0);
		return(req.parseChunked());
	}
	return (1);
}

int	webserv::cgiRead(Request& req, string& c)
{
	char	buffer[16384];
	int len = read(req.getFdout(), buffer, sizeof(buffer));
	if (len < 0)
	{
		if (req.getFdout() > 1)
			close(req.getFdout());
		throw ExCgi();
	}
	if (len < 16384)
		req.setCgiComplete(true);
	c.append(buffer, len);

	// if (req.getHeaderEnd() == string::npos)
	// {
	// 	req.setHeaderEnd(req.getBuff().find("\r\n\r\n"));
	// 	if (req.getHeaderEnd() != string::npos)
	// 		req.HTTParse();// parse headers pls
	// }
	// size_t headerEnd = req.getHeaderEnd();
	// if (headerEnd != string::npos)// Header is complete, parse body progressively
	// {
	// 	if (req.getBodySize() != string::npos && req.getBodySize() == 0)
	// 		return (req.complete(), 0);
	// 	return(req.parseChunked());
	// }
	return (0);
}

// GETTERS
vector<Request> webserv::getRequest()
{
	return _req;
}
