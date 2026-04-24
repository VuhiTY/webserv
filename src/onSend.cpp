#include "webserv.hpp"


void	webserv::html_template(string &content, Request req)
{
	//req.printRequest();
	User* my_user = session_user_exist();
	map<string, string>	gotCookies = req.getCookies();
	string theme = map_find(gotCookies, "theme", "light");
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
	activity.push_back(_settings.find("Listing") && _settings["Listing"].getNum());
	toadd.push_back(listing(_dir));
	templ.push_back("MINIPROFILE");
	activity.push_back(true);
	if (my_user != NULL)
	{
		if (my_user->getName().size() > 15)
			toadd.push_back("<a href=\"/Login\" class=\"miniprofile\">" + my_user->getName().substr(0, 12) + "...</a>");
		else
			toadd.push_back("<a href=\"/Login\" class=\"miniprofile\">" + my_user->getName() + "</a>");
	}
	else
		toadd.push_back("<a href=\"/Login\" class=\"miniprofile\">miniprofile</a>");
	templ.push_back("PFP");
	activity.push_back(true);
	if (my_user != NULL)
		toadd.push_back(my_user->ppMaker());
	else
		toadd.push_back("<img id=\"pfp\" class=\"pfp\" src=\"/favicon.ico\">");
                                                                                                                                                                    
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
				content.erase(start, end - start + tofind.size());
		}
	}
}

string    webserv::headerMaker(string file, string c, string x, size_t l, Request req)
{
    (void)file;
    int                code = 0;
    stringstream    ss(c);
    ostringstream    oss;
    ss >> code;
    if (codes.getMap().find(c) == codes.getMap().end())
        return (cout << "wrong code (not in the html_codes.json file)" << endl, onSendErr("500", 0, req), oss.str());
    oss << "HTTP/1.1 " << c << " " << codes[c].getStr() << "\r\n";
    oss << "Cache-Control: no-cache, private\r\n";
    if (code >= 300 && code < 400)
         oss << "Location: " << _location << "\r\n";
    if (l > 0)
        oss << "Content-Type: " << creaType(x) << "\r\n";
    oss << "Content-Length: " << l << "\r\n";
	if (req.getHeaders().find("Connection") != req.getHeaders().end())
		oss << "Connection: " << req.getHeaders().find("Connection")->second << "\r\n";
	else
		oss << "Connection: keep-alive\r\n";
    // NEED SETCOOKIE PER SETTING; UPDATE
    for (size_t i = 0; i < _cookie.size(); i++)
        oss << _cookie[i] << "\r\n";
    oss << "\r\n";
    return (oss.str());
}

int    webserv::onSendErr(string c, int retbody, Request& req) // cuz nilde is crying
{
	if (c == "408")
		cout << C::y1 << c << C::e << "\n\n";
    string filename = "Data/errors_html/" + c + ".html";
    std::ifstream f(filename.c_str());
    if (f.fail())
        return (cerr << "no error.html found !!!" << endl, onSendErr("500", retbody, req));
    if (req.getSentSize() == 0)
	{
        req.setToSend(contentGenErr(filename, c, retbody, req));
	}

	// cout << "TO : " << m[isock].fd << "\n'" << req.getToSend().data() << "' -" << req.getToSend().size() << endl;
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
    return (0);
}

string webserv::contentGenErr(string filename, string c, int retbody, Request req)
{
    ostringstream oss;
    string content;
    std::ifstream f(filename.c_str());
    if (f)
    {
        ostringstream ss;
        ss << f.rdbuf();
        content = ss.str();
    }
    oss << headerMaker(filename, c, ".html", content.size(), req);
    if (retbody == true && !content.empty())
        oss << content;
    // cout << oss.str() << endl;
    return (oss.str());
}

string webserv::contentGen(string file, string c, int retbody, Request req)
{
	/*if (req.isCgi())
	{
		int fd = 1;
		pi(fd);
		return ();
	}*/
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
	// cout << "TO : " << m[isock].fd << "\n'" << req.getToSend().data() << "' -" << req.getToSend().size() << endl;

	ostringstream oss;
    oss << headerMaker(file, c, ext, content.size(), req);

	if (retbody == true && !content.empty())
		oss << content;

	return (oss.str());
}

int	webserv::onSend(string file, string c, int retbody, Request& req)
{
	if (req.getSentSize() == 0)
	{
		req.setToSend(contentGen(file, c, retbody, req));
	}

	// cout << "TO : " << m[isock].fd << "\n'" << req.getToSend().data() << "' -" << req.getToSend().size() << endl;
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
	return (0);
}
