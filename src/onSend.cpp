#include "webserv.hpp"


void	webserv::html_template(string &content, Request req)
{
	//req.printRequest();
	User* my_user = session_user_exist();
	map<string, string>	gotCookies = req.getCookies();
	string theme = map_find(gotCookies, "theme", "light");
	/*string theme = "light";
	if (!gotCookies.empty())
	{
		map<string, string>::iterator it = gotCookies.find("theme");
		if (it != gotCookies.end())
			theme = it->second;
	}*/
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
	toadd.push_back(listing(_dir));
	// cout << "MDLKMDFLDSMFLKDSMFLDSM = " << _dir << endl;
                                                                                                                                                                    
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

string	webserv::headerMaker(string file, string c, string x, size_t l)
{
	cout << "Gonna make " << file << " status " << c << endl;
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
	 	oss << "Location: " << _location << "\r\n"; // gotta update this to put URI instead (and its not exactly the file itself but the change in the request (i.e. '/directory' -> '/directory/')) // long ass comment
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

int	webserv::onSendErr(string c, int retbody) // cuz nilde is crying
{
	cout << "SENDING ERROR" << endl;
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
		ss << "\nFROM : " << m[isock].fd << endl;
		content = ss.str();
	}
	oss << headerMaker(filename, c, ".html", content.size());
	if (oss.str().empty())
		return (1);
	if (retbody == true)
		oss << content;
	string msg = oss.str();
	// cout << msg << endl << "-----------------------------------------" << endl;
	cout << "TO : " << m[isock].fd << endl;
	// cout << "TO : " << m[isock].fd << "\n'" << msg.data() << "' -" << msg.size() << endl;
	int bs = send(m[isock].fd, msg.c_str(), msg.size(), 0);
	if (bs < (int)msg.size())
		cout << "Issue with send" << endl;
	return (0);
}

string webserv::contentGen(string file, string c, int retbody, Request req)
{
	cout << "Gonna send " << file << " status " << c << " + " << retbody << endl;
	string ext = getExtension(file);
	std::ifstream f(file.c_str());
	string content;
	if (f)
	{
		ostringstream ss;
		ss << f.rdbuf();
		ss << "\nFROM : " << m[isock].fd << endl;
		content = ss.str();
		if (ext == ".html")
			html_template(content, req);
	}	// Convert to string

	ostringstream oss;
    oss << headerMaker(file, c, ext, content.size());

	if (retbody == true)
	{
		/*if (content.empty())
			oss << "<h1>wtf\?\?</h1>";
		else*/
		if (!content.empty())
			oss << content;
	}

	return (oss.str());
}

int	webserv::onSend(string file, string c, int retbody, Request& req)
{
	cout << "SENDING RESPONSE" << endl;
	if (req.getSentSize() == 0)
		req.setToSend(contentGen(file, c, retbody, req));
	else
		req.getToSend().erase(0, req.getSentSize());

	cout << "TO : " << m[isock].fd << endl;
	// cout << "TO : " << m[isock].fd << "\n'" << req.getToSend().data() << "' -" << req.getToSend().size() << endl;
	int wr = send(m[isock].fd, req.getToSend().data(), req.getToSend().size(), 0);
	if (wr < 0)
		cerr << "write error" << endl;
	if (wr < static_cast<int>(req.getToSend().size()))
	{
		cout << C::m << "Will send again" << C::e << endl;
		req.sizeSent(wr);
		return 1;
	}
	req.sizeSent(wr);
	cout << C::m << "Send all done" << C::e << endl;
	return (0);
}
