#include "webserv.hpp"

string	webserv::headerMaker(string c, size_t l)
{
	(void)l;
	std::ostringstream oss;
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
}

string	webserv::headerMaker(string c, string x, size_t l)
{
	(void)l;
	std::ostringstream oss;
	if (codes.getMap().find(c) == codes.getMap().end())
		return (cout << "wrong code (not in the html_codes.json file)" << endl, onSendErr("500", 0), oss.str());
	oss << "HTTP/1.1 " << c << " " << codes[c].getStr() << "\r\n";
	oss << "Cache-Control: no-cache, private\r\n";
	if (x == ".css")
		oss << "Content-Type: text/css\r\n";
	else if (x == ".html")
		oss << "Content-Type: text/html; charset=utf-8\r\n";
	else if (x == ".ico")
		oss << "Content-Type: image/x-icon\r\n";
	else if (x == ".json")
		oss << "Content-Type: application/json\r\n";
	else
		oss << "Content-Type: image/gif\r\n";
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
}

int	webserv::onSendErr(string c, int h) // cuz nilde is crying
{
	std::ostringstream oss;
	std::string filename = "Data/errors_html/" + c + ".html";
	std::ifstream f(filename.c_str());
	if (f.fail())
		return (std::cerr << "no error.html found !!!" << endl, 1);
	std::string content;
	if (f)
	{
		std::ostringstream ss;
		ss << f.rdbuf();
		content = ss.str();
	}
	oss << headerMaker(c, content.size());
	if (oss.str().empty())
		return (1);
	if (h == 0)
		oss << content;
	string msg = oss.str();
	int bs = send(m[isock].fd, msg.c_str(), msg.size(), 0);
	if (bs < (int)msg.size())
		cout << "Issue with send" << endl;
	onDisconnect();
	return (0);
}

void	webserv::html_template(string &content)
{
	User* my_user = session_user_exist();
	size_t body_class = content.find("<body>");
	if (body_class == string::npos)
		return ;
	if (my_user != NULL && my_user->getTheme())
		content.insert(body_class + 5, " class=\"dark\"");

	vector<string>	templ;
	vector<bool>	activity;
	templ.push_back("USER");
	activity.push_back(my_user != NULL);
	templ.push_back("DEFAULT");
	activity.push_back(my_user == NULL);
	// cout << "User: " << sessionId << endl;
                                                                                                                                                                    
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
				// cout << "1DELETED = \"" << content.substr(end, tofind.size());
				content.erase(end, tofind.size());
				// cout << "\" + \"" << content.substr(start, tofind.size() - 4) << "\"" << endl;
				content.erase(start, tofind.size() - 4);
			}
			else
			{
				// cout << "2DELETED = \"" << content.substr(start, end - start + tofind.size()) << "\"" << endl;
				content.erase(start, end - start + tofind.size());
			}
		}
	}
}

int	webserv::onSend(string co, int h) //send message to client
{
	map<string, ConfigC> ugly = c.get<map<string, ConfigC> >();
	map<string, ConfigC> d = ugly.at("default").get<map<string, ConfigC> >();
	string path = d.at("Home").get<string>();
	std::ifstream f(path.c_str());
	std::string content;
	if (f)
	{
		std::ostringstream ss;
		ss << f.rdbuf();
		content = ss.str();
		html_template(content);
	}
	std::ostringstream oss;
	oss << headerMaker(co, content.size());
	if (h == 0)
	{
		if (oss.str().empty())
			return (1);
		if (h == 0)
			oss << content;
	}
	string msg = oss.str();
	int bs = send(m[isock].fd, msg.c_str(), msg.size(), 0);
	if (bs < (int)msg.size())
		cout << "Issue with send" << endl;
	onDisconnect();
	return (0);
}

int	webserv::onSend(string file, string c, int h)
{
	string ext = getExtension(file);
	std::ifstream f(file.c_str());
	std::string content;
	if (f)
	{
		std::ostringstream ss;
		ss<<f.rdbuf();
		content = ss.str();
		if (ext == ".html")
			html_template(content);
	}	// Convert to string

	ostringstream oss;
    //oss << "HTTP/1.1 404 Not Found\r\n";
    oss << headerMaker(c, ext, content.size());

	if (h == 0)
	{
		if (content.empty())
			oss << "<h1>wtf\?\?</h1>";
		else
			oss << content;
	}

	string html = oss.str();

	if (ext == ".json")
	{
		cout << html << endl << endl << endl << endl;
	}

	int wr = send(m[isock].fd, html.data(), html.size(), 0);
	if (wr < static_cast<int>(html.size()))
		cerr << "write error" << endl;

	onDisconnect();
	return (0);
}

// int	webserv::onSendErr(string c) // cuz nilde is crying
// {
// 	std::ostringstream oss;
// 	std::string filename = "Data/errors_html/" + c + ".html";
// 	std::ifstream f(filename.c_str());
// 	if (f.fail())
// 		return (std::cerr << "no error.html found !!!" << endl, 1);
// 	std::string content;
// 	if (f)
// 	{
// 		std::ostringstream ss;
// 		ss << f.rdbuf();
// 		content = ss.str();
// 	}
// 	oss << headerMaker(c, content.size());
// 	if (oss.str().empty())
// 		return (1);
// 	oss << content;
// 	string msg = oss.str();
// 	int bs = send(m[isock].fd, msg.c_str(), msg.size(), 0);
// 	if (bs < (int)msg.size())
// 		cout << "Issue with send" << endl;
// 	onDisconnect();
// 	return (0);
// }

// int	webserv::onSend(string co) //send message to client
// {
// 	map<string, ConfigC> ugly = c.get<map<string, ConfigC> >();
// 	map<string, ConfigC> d = ugly.at("default").get<map<string, ConfigC> >();
// 	string path = d.at("Home").get<string>();
// 	std::ifstream f(path.c_str());
// 	std::string content;
// 	if (f)
// 	{
// 		std::ostringstream ss;
// 		ss << f.rdbuf();
// 		content = ss.str();
// 	}
// 	std::ostringstream oss;
// 	oss << headerMaker(co, content.size());
// 	if (oss.str().empty())
// 		return (1);
// 	oss << content;
// 	string msg = oss.str();
// 	int bs = send(m[isock].fd, msg.c_str(), msg.size(), 0);
// 	if (bs < (int)msg.size())
// 		cout << "Issue with send" << endl;
// 	onDisconnect();
// 	return (0);, int h
// }

// int	webserv::onSendHEAD(string co) //send message to client
// {
// 	map<string, ConfigC> ugly = c.get<map<string, ConfigC> >();
// 	map<string, ConfigC> d = ugly.at("default").get<map<string, ConfigC> >();
// 	string path = d.at("Home").get<string>();
// 	std::ifstream f(path.c_str());
// 	std::string content;
// 	if (f)
// 	{
// 		std::ostringstream ss;
// 		ss << f.rdbuf();
// 		content = ss.str();
// 	}
// 	std::ostringstream oss;
// 	oss << headerMaker(co, content.size());
// 	if (oss.str().empty())
// 		return (1);
// 	// oss << content;
// 	string msg = oss.str();
// 	int bs = send(m[isock].fd, msg.c_str(), msg.size(), 0);
// 	if (bs < (int)msg.size())
// 		cout << "Issue with send" << endl;
// 	onDisconnect();
// 	return (0);
// }

// int webserv::onSendHEAD(string file, string co)
// {
// 	std::ifstream f(file.c_str());
// 	std::string content;
// 	if (f)
// 	{
// 		std::ostringstream ss;
// 	// Read entire file into stringstream
// 		ss<<f.rdbuf();

// 		content = ss.str();
// 	}	// Convert to string

// 	ostringstream oss;
//     //oss << "HTTP/1.1 404 Not Found\r\n";
// 	string ext = getExtension(file);
//     oss << headerMaker(co, ext, content.size());

// 	// if (content.empty())
// 	// 	oss << "<h1>wtf\?\?</h1>";
// 	// else
// 	// 	oss << content;

// 	string html = oss.str();

// 	int wr = write(m[isock].fd, html.data(), html.size());
// 	if (wr < static_cast<int>(html.size()))
// 		cerr << "write error" << endl;

// 	onDisconnect();
// 	return (0);
// }

/*int	webserv::onSend() //send message to client
{
// 	std::ostringstream tmp;
// 	tmp << "<h1>mamamiiiiia<h1>";
// 	string content = tmp.str();*

	std::ifstream f("Data/Title.html");
	std::string content;
	if (f)
	{
		std::ostringstream ss;
	// Read entire file into stringstream
		ss << f.rdbuf();
	// Convert to string
		content = ss.str();
	}
	std::ostringstream oss;
	oss << "HTTP/1.1 200 OK\r\n";
	oss << "Cache-Control: no-cache, private\r\n";
	oss << "Content-Type: text/html; charset=utf-8\r\n"; //needs to be modified for content
	oss << "Content-Length: " << content.size() << "\r\n";
	// oss << "Connection: close\r\n";
	oss << "\r\n";
	oss << content;
	string msg = oss.str(); //temporary easy html => needs to read from real html

	int bs = send(m[isock].fd, msg.c_str(), msg.size(), 0);
	if (bs < (int)msg.size())
		cout << "Issue with send" << endl;

	onDisconnect();
	return (0);
}*/

// onSend but you can specify the file you want to send
// int webserv::onSend(string file)
// {
// 	std::ifstream f(file.c_str());
// 	std::string content;
// 	if (f)
// 	{
// 		std::ostringstream ss;
// 	// Read entire file into stringstream
// 		ss<<f.rdbuf();

// 		content = ss.str();
// 	}	// Convert to string

// 	ostringstream oss;
//     //oss << "HTTP/1.1 404 Not Found\r\n";
// 	string ext = getExtension(file);
//     oss << headerMaker("200", ext, content.size());

// 	if (content.empty())
// 		oss << "<h1>wtf\?\?</h1>";
// 	else
// 		oss << content;

// 	string html = oss.str();

// 	int wr = write(m[isock].fd, html.data(), html.size());
// 	if (wr < static_cast<int>(html.size()))
// 		cerr << "write error" << endl;

// 	onDisconnect();
// 	return (0);
// }

// onSend but you can specify the file you want to send
// int webserv::onSend_tst(string file, string c)
// {
// 	std::ifstream f(file.c_str());
// 	std::string content;
// 	if (f)
// 	{
// 		std::ostringstream ss;
// 	// Read entire file into stringstream
// 		ss<<f.rdbuf();

// 		content = ss.str();
// 	}	// Convert to string

// 	ostringstream oss;
//     //oss << "HTTP/1.1 404 Not Found\r\n";
// 	string ext = getExtension(file);
//     oss << headerMaker(c, ext, content.size());

// 	if (content.empty())
// 		oss << "<h1>wtf\?\?</h1>";
// 	else
// 		oss << content;

// 	string html = oss.str();

// 	int wr = write(m[isock].fd, html.data(), html.size());
// 	if (wr < static_cast<int>(html.size()))
// 		cerr << "write error" << endl;

// 	onDisconnect();
// 	return (0);
// }
