#include "webserv.hpp"

/*string	webserv::headerMaker(string c, size_t l)
{
	(void)l;
	ostringstream oss;
	if (codes.getMap().find(c) == codes.getMap().end())
		return (cout << "wrong code (not in the html_codes.json file)" << endl, onSendErr("500", 0), oss.str());
	oss << "HTTP/1.1 " << c << " " << codes[c].getStr() << "\r\n";
	oss << "Cache-Control: no-cache, private\r\n";
	oss << "Content-Type: text/html; charset=utf-8\r\n";
	// oss << "Content-Length: " << l << "\r\n";
	oss << "Connection: close\r\n";
	for (size_t i = 0; i < _cookie.size(); i++)
	{
		if (i > 1)
			oss << "; " << _cookie[i];
		else
			oss << _cookie[i];
	}
	if (!_cookie.empty())
		oss << "\r\n";
	oss << "\r\n";
	return (oss.str());
}*/

void	webserv::html_template(string &content, Request req)
{
	//req.printRequest();
	User* my_user = session_user_exist();
	map<string, string>	gotCookies = req.getCookies();
	string theme = "light";
	if (!gotCookies.empty())
	{
		map<string, string>::iterator it = gotCookies.find("theme");
		if (it != gotCookies.end())
			theme = it->second;
	}
	size_t body_class = content.find("<body>");
	if (body_class == string::npos)
		return ;
	if ((my_user != NULL && my_user->getTheme()) || theme == "dark")
		content.insert(body_class + 5, " class=\"dark\"");

	vector<string>	templ;
	vector<bool>	activity;
	vector<string>	toadd;
	templ.push_back("USER");
	activity.push_back(my_user != NULL);
	toadd.push_back("");
	templ.push_back("DEFAULT");
	activity.push_back(my_user == NULL);
	toadd.push_back("");
	templ.push_back("LISTING");
	activity.push_back(true);
	toadd.push_back(listing("./"));
                                                                                                                                                                    
	for (size_t it = 0; it < templ.size(); it++)
	{
		size_t start = 0;
		while (start < content.size())
		{
			string	tofind("{{}}");
			tofind.insert(2, templ[it]);
			size_t start = content.find(tofind);
			if (start == string::npos)
				break ;
			tofind.insert(2, "END_");
			size_t end = content.find(tofind, start);
			if (end == string::npos)
				break ;
			if (activity[it])
			{
				content.erase(end, tofind.size());
				content.erase(start, tofind.size() - 4);
				if (!toadd[it].empty())
					content.insert(start, toadd[it]);
			}
			else
			{
				content.erase(start, end - start + tofind.size());
			}
		}
	}
}

/*string	webserv::headerMaker(string c, string x, size_t l)
{
	(void)l;
	ostringstream oss;
	if (codes.getMap().find(c) == codes.getMap().end())
		return (cout << "wrong code (not in the html_codes.json file)" << endl, onSendErr("500", 0), oss.str());
	oss << "HTTP/1.1 " << c << " " << codes[c].getStr() << "\r\n";
	oss << "Cache-Control: no-cache, private\r\n";
	if (c == "303")
		oss << "Location: /\r\n";
	if (x == ".css")
		oss << "Content-Type: text/css\r\n";
	else if (x == ".html")
		oss << "Content-Type: text/html; charset=utf-8\r\n";
	else if (x == ".ico")
		oss << "Content-Type: image/x-icon\r\n";
	else if (x == ".json")
		oss << "Content-Type: application/json\r\n";
	else if (c != "201")// NEED CHANGE
		oss << "Content-Type: image/gif\r\n";
	oss << "Content-Length: " << l << "\r\n";
	oss << "Connection: close\r\n";
	// NEED SETCOOKIE PER SETTING; UPDATE
	for (size_t i = 0; i < _cookie.size(); i++)
		oss << _cookie[i] << "\r\n";
	if (!_cookie.empty())
		oss << "\r\n";
	oss << "\r\n";
	return (oss.str());
}*/

string	webserv::headerMaker(string file, string c, string x, size_t l)
{
	(void)file;
	int				code = 0;
	stringstream	ss(c);
	ostringstream	oss;
	ss >> code;
	if (codes.getMap().find(c) == codes.getMap().end())
		return (cout << "wrong code (not in the html_codes.json file)" << endl, onSendErr("500", 0), oss.str());
	oss << "HTTP/1.1 " << c << " " << codes[c].getStr() << "\r\n";
	oss << "Cache-Control: no-cache, private\r\n";
	if (code >= 300 && code < 400)// FIX THIS DUMBASS BC LOGOUT TO LOGIN DIES
	//	oss << "Location: /\r\n";
	 	oss << "Location: " << file << "\r\n"; // gotta update this to put URI instead (and its not exactly the file itself but the change in the request (i.e. '/directory' -> '/directory/')) // long ass comment
	// if (c == "303")
	// 	oss << "Location: /\r\n";
	// if (c == "301")
	// 	oss << "Location: " << file << "\r\n";
	if (l > 0)
		oss << "Content-Type: " << creaType(x) << "\r\n";
	oss << "Content-Length: " << l << "\r\n";
	oss << "Connection: keep-alive\r\n";
	// NEED SETCOOKIE PER SETTING; UPDATE
	for (size_t i = 0; i < _cookie.size(); i++)
		oss << _cookie[i] << "\r\n";
	if (!_cookie.empty())
		oss << "\r\n";
	oss << "\r\n";
	return (oss.str());
}

int	webserv::onSendErr(string c, int h) // cuz nilde is crying
{
	ostringstream oss;
	string filename = "Data/errors_html/" + c + ".html";
	std::ifstream f(filename.c_str());
	if (f.fail())
		return (cerr << "no error.html found !!!" << endl, 1);
	string content;
	if (f)
	{
		ostringstream ss;
		ss << f.rdbuf();
		content = ss.str();
	}
	oss << headerMaker(filename, c, ".html", content.size());
	if (oss.str().empty())
		return (1);
	if (h == 0)
		oss << content;
	string msg = oss.str();
	int bs = send(m[isock].fd, msg.c_str(), msg.size(), 0);
	if (bs < (int)msg.size())
		cout << "Issue with send" << endl;
	return (0);
}

string webserv::contentGen(string file, string c, int h, Request req)
{
	string ext = getExtension(file);
	std::ifstream f(file.c_str());
	string content;
	if (f)
	{
		ostringstream ss;
		ss << f.rdbuf();
		content = ss.str();
		if (ext == ".html")
			html_template(content, req);
	}	// Convert to string

	ostringstream oss;
    oss << headerMaker(file, c, ext, content.size());

	if (h == 0)
	{
		if (content.empty())
			oss << "<h1>wtf\?\?</h1>";
		else
			oss << content;
	}

	return (oss.str());
}

int	webserv::onSend(string file, string c, int h, Request& req)
{
	if (req.getSentSize() == 0)
		req.setToSend(contentGen(file, c, h, req));
	else
	{
		req.getToSend().erase(0, req.getSentSize());
		// cout << "this should be the same: " << req.getToSend().size() << endl;
	}
	size_t y = req.getSentSize();

	int wr = send(m[isock].fd, req.getToSend().data(), req.getToSend().size(), 0);
	if (wr < 0)
		cerr << "write error" << endl;
	if (wr < static_cast<int>(req.getToSend().size()))
	{
		cout << "needed to send: " << req.getToSend().size() - wr << endl; 
		req.sizeSent(wr);
		if (!(req.getSock().events & POLLOUT))
		{
			req.getSock().events |= POLLOUT;
			m[isock].events |= POLLOUT;
		}
		return 1;
	}
	if (y > 0)
		cout << "sent " << wr << endl;
	req.sizeSent(wr);
	return (0);
}
