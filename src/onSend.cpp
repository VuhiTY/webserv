#include "webserv.hpp"


void	webserv::html_template(string &content, Request& req)
{
	User* my_user = session_user_exist(req._sessionId);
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
	activity.push_back(req._settings.find("Listing") && req._settings["Listing"].getNum());
	toadd.push_back(listing(req._location, req._dir));
	templ.push_back("MINIPROFILE");
	activity.push_back(true);
	if (my_user != NULL)
	{
		if (my_user->getName().size() > 15)
			toadd.push_back("<a href=\"/Login/\" class=\"miniprofile\">" + my_user->getName().substr(0, 12) + "...</a>");
		else
			toadd.push_back("<a href=\"/Login/\" class=\"miniprofile\">" + my_user->getName() + "</a>");
	}
	else
		toadd.push_back("<a href=\"/Login/\" class=\"miniprofile\">miniprofile</a>");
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

string	webserv::headerMaker(string x, size_t l, Request& req)
{
	stringstream	ss;
	ostringstream	oss;
	ss << req.getCode();
	if (codes.getMap().find(ss.str()) == codes.getMap().end())
	{
		req.setCode(500);
		cout << "wrong code (not in the html_codes.json file)" << endl;
		return (onSendErr(0, req), oss.str());
	}
	oss << "HTTP/1.1 " << req.getCode() << " " << codes[ss.str()].getStr() << "\r\n";
	oss << "Cache-Control: no-cache, private\r\n";
	cout << C::g << "Will start with\nlocation = '" << req._location << "'\naddress = '" << req._redirect << "'" << C::e << endl;
	if (req.getCode() >= 300 && req.getCode() < 400)
		 oss << "Location: " << req._location << "\r\n";
	if (l > 0)
		oss << "Content-Type: " << creaType(x) << "\r\n";
	if (req.isCgiComplete() == true)
		oss << "Content-Length: " << l << "\r\n";
	else
		oss << "Transfer-Encoding: chunked\r\n";
	if (req.getHeaders().find("Connection") != req.getHeaders().end())
		oss << "Connection: " << req.getHeaders().find("Connection")->second << "\r\n";
	else
		oss << "Connection: keep-alive\r\n";
	// NEED SETCOOKIE PER SETTING; UPDATE
	for (size_t i = 0; i < req._cookie.size(); i++)
		oss << req._cookie[i] << "\r\n";
	oss << "\r\n";
	return (oss.str());
}

int    webserv::onSendErr(int retbody, Request& req) // cuz nilde is crying
{
	// if (c == "408")
		// cout << C::y1 << req.getCode() << C::e << "\n\n";
	stringstream	ss;
	ss << req.getCode();
	string filename = "Data/errors_html/" + ss.str() + ".html";
	std::ifstream f(filename.c_str());
	if (f.fail())
	{
		req.setCode(500);
		cerr << "no error.html found !!!" << endl;
		return (onSendErr(retbody, req));
	}
	if (req.getSentSize() == 0)
		req.setToSend(contentGen(filename, retbody, req));
	else
	{
		string content;
		// cout << C::v;
		cgiRead(req, content);
		// cout << C::x;
		std::stringstream ss;
		ss << std::hex << content.size();
		ss << "\r\n";
		content.insert(0, ss.str());
		content += "\r\n";
		if (req.isCgiComplete() == true)
			content += "0\r\n\r\n";
		req.setToSend(req.getToSend() + content);
	}
	// cout << "TO : " << m[isock].fd << "\n'" << req.getToSend().data() << "' -" << req.getToSend().size() << endl;
	int wr = send(m[isock].fd, req.getToSend().data(), req.getToSend().size(), 0);
	if (wr < 0)
		cerr << "write error" << endl;
	if (req.isCgiComplete() == false || wr < static_cast<int>(req.getToSend().size()))
	{
		req.sizeSent(wr);
		req.getToSend().erase(0, req.getSentSize());
		return (1);
	}
	req.killtmp();
	req.sizeSent(wr);
	return (0);
}

/*string webserv::contentGen(string file, int retbody, Request req)
{
	string ext = getExtension(file);
	std::ifstream f(file.c_str());
	ostringstream oss;
	string content;
	if (f)
	{
		ostringstream ss;
		ss << f.rdbuf();
		content = ss.str();
		if (ext == ".html")
			html_template(content, req);
	}
	// cout << "TO : " << m[isock].fd << "\n'" << req.getToSend().data() << "' -" << req.getToSend().size() << endl;
	oss << headerMaker(ext, content.size(), req);
	if (retbody == true && !content.empty())
		oss << content;
	return (oss.str());
}*/

string webserv::contentGen(string file, int retbody, Request& req)
{
	size_t l = 0;
	ostringstream oss;
	string ext = getExtension(file);
	struct stat st;
	bool badstat = stat(file.c_str(), &st);
	bool isdir = false;
	if (!badstat)
		isdir = S_ISDIR(st.st_mode);
	int fd = -1;
	if (!isdir)
		fd = open(file.c_str(), O_RDONLY);
	if (fd < 0)
		retbody = false;
	// cout << "fd = " << fd << ", filename = '" << file.c_str() << "'" << endl;
	req.setFdout(fd);
	string content;
	if (retbody == true)
	{
		cgiRead(req, content);
		if (ext == ".html" && req.isCgiComplete() == true)
			html_template(content, req);
		l = content.size();
	}
	else
	{
		req.setCgiComplete(true);
		//struct stat	statThingie;
		if (!badstat && !isdir)
			l = st.st_size;
		else
			l = 0;


	}
	// cout << "TO : " << m[isock].fd << "\n'" << req.getToSend().data() << "' -" << req.getToSend().size() << endl;
	oss << headerMaker(ext, l, req);
	if (req.isCgiComplete() == false)
	{
		std::stringstream ss;
		ss << std::hex << content.size();
		ss << "\r\n";
		content.insert(0, ss.str());
		content += "\r\n";
	}
	if (!content.empty())
		oss << content;
	return (oss.str());
}

int	webserv::onSend(string file, int retbody, Request& req)
{
	if (req.getSentSize() == 0)
		req.setToSend(contentGen(file, retbody, req));
	else
	{
		string content;
		cgiRead(req, content);
		std::stringstream ss;
		ss << std::hex << content.size();
		ss << "\r\n";
		content.insert(0, ss.str());
		content += "\r\n";
		if (req.isCgiComplete() == true)
			content += "0\r\n\r\n";
		req.setToSend(req.getToSend() + content);
	}
	//cout << C::y << "Is complete = " << req.isCgiComplete() << C::e << endl;
	//cout << "TO : " << m[isock].fd << "\n'" << req.getToSend().data() << "' -" << req.getToSend().size() << endl;
	// cout << " finished";
	int wr = send(m[isock].fd, req.getToSend().data(), req.getToSend().size(), 0);
	if (wr < 0)
		cerr << "write error" << endl;
	if (wr < static_cast<int>(req.getToSend().size()))
		cerr << "write error2" << endl;
	// if (req.isCgiComplete() == false)
		// cout << " exit 1" << endl;
	if (req.isCgiComplete() == false || wr < static_cast<int>(req.getToSend().size()))
	{
		req.sizeSent(wr);
		req.getToSend().erase(0, wr);
		return (1);
	}
	// cout << " exit 0" << endl;
	req.killtmp();
	req.sizeSent(wr);
	req.getToSend().erase(0, wr);
	return (0);
}
