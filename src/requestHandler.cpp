#include "include.h"
#include "webserv.hpp"
#include "request.hpp"

static string abs_rel(string ogpath, string newpath)
{
	bool print = false;
	if (newpath.empty() || newpath == "./")
		return (ogpath);
	if (ogpath.empty())
		return (newpath);
	size_t starting_point = newpath.find('/');
	if (starting_point == string::npos)
	{
		if (print)
		{
			cout << "unexpected entry '" << newpath << "' -> '" << ogpath << "'" << endl;
		}
		return (ogpath);
	}
	if (starting_point == 0) // ABSOLUTE
	{
		if (print)
		{
			cout << "ABSOLUTE '" << ogpath << "' -> '" << newpath << "'" << endl;
		}
		return (newpath);
	} // RELATIVE
	string entry = newpath.substr(0, starting_point);
	if (entry == "..")
	{
		if (print)
			cout << "found a back in " << ogpath << " + " << newpath << endl;
		starting_point = newpath.find('/', starting_point + 1);
		if (starting_point == string::npos || starting_point == newpath.size() - 1)
			entry = newpath.erase(0, 1);// ../* -> ./*
		else
			entry = newpath.erase(0, 3);// ../ -> *
		//entry = newpath.substr(0, starting_point);
		if (entry != "./" && entry != "../")
			newpath = "./" + newpath;
		// newpath = newpath.substr(2, newpath.size());
		size_t toback = ogpath.find_last_of('/', ogpath.size() - 2);
		// "../" "../../" "../abc/"
		if (toback != string::npos)
			ogpath = ogpath.substr(0, toback + 1);
		if (print)
			cout << "relaunch with " << ogpath << " + " << newpath << endl;
		return (abs_rel(ogpath, newpath));
	}
	else if (entry != ".")
	{
		if (print)
		{
			cout << "unexpected entry '" << newpath << "' -> '" << ogpath << "'" << endl;
		}
		return (ogpath);
	}
	size_t ending_point = ogpath.find_last_of('/');
	size_t toerase = 1;													   // additon on file or unexpected string?
	if (ending_point != string::npos && ending_point == ogpath.size() - 1) // normal addition
		toerase = 2;
	newpath.erase(0, toerase);
	if (toerase == 2)
		newpath = ogpath + newpath;
	else if (toerase == 1 && ending_point != string::npos)
		newpath = ogpath.substr(0, ending_point) + newpath;
	if (print)
	{
		cout << "RELATIVE '" << ogpath << "' -> '" << newpath << "'" << endl;
	}
	return (newpath);
}

static void	freeCharArray(char** arr)
{
    for (size_t i = 0; arr[i] != NULL; i++)
        delete[] arr[i];
    delete[] arr;
}

static char	*toEnv(string s1, string s2)
{
	for (size_t l = 0; l < s1.size(); l++)
	{
		if (s1[l] == '-')
			s1[l] = '_';
		if (isalpha(s1[l]))
			s1[l] = toupper(s1[l]);
	}
	string s = s1 + "=" + s2;
    char *result = new char[s.size() + 1];
    std::strcpy(result, s.c_str());
    return result;
}

char	**Request::envpmaker()
{
	char **arr = new char*[_headers.size() + 5];
	size_t l = 0;
	for (std::map<std::string, std::string>::iterator it = _headers.begin(); it != _headers.end(); it++)
	{
		arr[l] = toEnv(it->first, it->second);
		l++;
	}
	arr[l] = toEnv("REQUEST_METHOD", getMethod());
	l++;
	arr[l] = toEnv("QUERY_STRING", "");
	l++;
	arr[l] = toEnv("PATH_INFO", getPath());
	l++;
	arr[l] = toEnv("SERVER_PROTOCOL", getHTTPVersion());
	l++;
	arr[l] = NULL;
	return (arr);
}

pid_t	Request::execPy(int socket, string& retpath)
{
	(void)socket;
	//cout << path << "\n";
	int in_pipe[2];
	//int lala = 0;
	int fd = 1;
	string path = retpath;
	string tempfile = "tempo";
	retpath = tempfile;
	// int out_pipe[2];

	// cout << "FNLKDFLKDSMFLKDMFLDKMFDSLK = " << _body << endl;
	pipe(in_pipe);
	// pipe(out_pipe);

	size_t sizebd = _body.size();
	pid_t pid = fork();

	if (pid == 0)
	{
		std::string().swap(_body);
		// cout << "lala = " << _body.size() << endl;
		// CHILD
		//fd = socket;
		fd = open(tempfile.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
		dup2(in_pipe[0], STDIN_FILENO);
		dup2(fd, STDOUT_FILENO);

		//write(fd, _body.c_str(), _body.size());
		close(fd);

		close(in_pipe[1]);
		// close(out_pipe[0]);

		char *argv[] = {
			(char*)path.c_str(),
			NULL
		};

		// stringstream ss;
		// ss << sizebd;
		// string cl = "CONTENT_LENGTH=" + ss.str();
		// string pi = "PATH_INFO=" + path;

		// char *envp[] = {
		// 	(char*)"REQUEST_METHOD=POST",
		// 	(char*)"CONTENT_TYPE=application/x-www-form-urlencoded",
		// 	(char*)"SERVER_PROTOCOL=HTTP/1.1",
		// 	(char*)"HTTP_X_SECRET_HEADER_FOR_TEST=1",
		// 	(char*)pi.c_str(),
		// 	(char*)cl.c_str(),
		// 	NULL
		// };

		char **envp = envpmaker();

		for (size_t l = 0; envp[l] != NULL; l++)
			cerr << "'" << envp[l] << "'" << endl;

		execve(path.c_str(), argv, envp);
		freeCharArray(envp);
		exit(1);
	}
	else
	{
		// PARENT

		close(in_pipe[0]);
		// close(out_pipe[1]);

		// 🔥 envoyer body
		write(in_pipe[1], _body.c_str(), _body.size());
		std::string().swap(_body);
		close(in_pipe[1]);
		// redirect = tempfile;

		// 🔥 lire réponse
		// char buffer[4096];
		// int n = read(socket, buffer, sizeof(buffer));

		// string output(buffer, n);

		// cout << "n = " << buffer << endl;
		// send(socket, output.c_str(), output.size(), 0);

		// close(out_pipe[0]);
		// waitpid(pid, &lala, 0);
		// cout << "lala = " << lala << endl;
	}

	return pid;
}

string find_attribute(string list, string tofind)
{
	bool print = false;
	if (print)
		cout << "try to extract '" << tofind << "' from :'" << list << "'" << endl;
	if (list.empty())
		return ("");
	int mode = 0;
	string key;
	string value;
	for (size_t i = 0; i < list.size(); i++)
	{
		if (std::isspace(list[i]))
			continue;
		if (list[i] == ';')
		{
			if (tofind.empty() || key == tofind)
				break;
			key.clear();
			value.clear();
			mode = 1;
		}
		else if (list[i] == '=')
			mode = 2;
		else
		{
			if (mode == 2)
				value.push_back(list[i]);
			else
				key.push_back(list[i]);
		}
	}
	bool kill_string = true;
	if (kill_string && !value.empty() && value.size() >= 2)
	{
		value.erase(value.size() - 1, 1);
		value.erase(0, 1);
	}
	string ret = value;
	if (tofind.empty())
		ret = key;
	if (print)
		cout << "extracted '" << ret << "'" << endl;
	return (ret);
}

int webserv::handlePOSTwrite(string filename, string ext, string file_data, string& creation)
{
    if (filename.empty())
    {
        ostringstream timestamp;
        timestamp << static_cast<unsigned>(time(0));
        filename = abs_rel(redirect, "./upload_" + timestamp.str()); // generates a unique name for unnamed stuff
    }
    string path;
    if (!creation.empty())
        filename = creation;
    path = filename + ext;
    int i = 1;
    while (!access(path.c_str(), F_OK) && creation.empty())
    {
        path.clear();
        ostringstream num;
        num << "(" << i++ << ")";
        path = filename + num.str() + ext;
    } // if upload name already exist, adds a (copie++) and tries again

    cout << "writing POST in " << path << endl;
    std::ofstream new_file(path.c_str(), std::ios::binary); // always open in binary for safety
    if (!new_file.is_open())
        return 500;
    new_file.write(file_data.data(), file_data.size());
    new_file.close();
    creation = path;
    return (201);
}

int webserv::handlePOSTmultipart(string type, string body, string& creation)
{
	bool print = false;
	if (type.empty() || body.empty())
		return (cout << "emptybody" << endl, 400);

	// finds the boundary for a multipart form data
	string key = "boundary=";
	size_t boundary_start = type.find(key);
	if (boundary_start == string::npos)
		return (401);
	boundary_start += key.size();
	size_t boundary_end = type.find(";", boundary_start);
	if (boundary_end == string::npos)
		boundary_end = type.size();
	if (boundary_end - boundary_start < 1)
		return (400);
	string boundary = "--" + type.substr(boundary_start, boundary_end - boundary_start);
	if (print)
		cout << "'" << boundary << "'" << endl;

	// read through all subrequests
	boundary_start = body.find(boundary);
	size_t boundary_last = body.find(boundary + "--", boundary_start + 1);
	if (boundary_start == string::npos || boundary_last == string::npos)
		return (400);
	boundary_end = body.find(boundary, boundary_start + 1);
	int wrote = 0;
	while (boundary_end != string::npos)
	{
		// extract subrequest headers
		if (print)
			cout << "SUBREQUEST" << endl;
		string sub = body.substr(boundary_start + boundary.size(), boundary_end - (boundary_start + boundary.size()));
		size_t header_end = sub.find("\r\n\r\n");
		if (header_end == string::npos)
			continue;
		string subheader = sub.substr(0, header_end);
		if (subheader.size() >= 2 && subheader.substr(0, 2) == "\r\n")
			subheader.erase(0, 2);
		map<string, string> headers;
		string key;
		int mode = 0;
		for (size_t i = 0; i < subheader.size(); i++)
		{
			if (i + 1 < subheader.size() && subheader[i] == '\r' && subheader[i + 1] == '\n')
			{
				if (print && !key.empty())
					cout << "'" << key << "' : '" << headers[key] << "'" << endl;
				mode = 0;
				key.clear();
				i++;
			}
			if (subheader[i] == ':')
				mode = 1;
			if (subheader[i] == ':' || std::isspace(subheader[i]))
				continue;
			if (!mode)
				key.push_back(subheader[i]);
			else if (!key.empty())
				headers[key].push_back(subheader[i]);
		}

		// parse subrequest headers -> filename + extension
		string filename;
		string extension = creaExt(headers["Content-Type"]); // default to .bin
		string holder = headers["Content-Disposition"];
		if (!holder.empty())
		{
			filename = find_attribute(holder, "filename");
			string found_ext = getExtension(filename);
			if (found_ext != "noext")
			{
				filename = filename.substr(0, filename.find(found_ext));
				extension = found_ext;
			}
			if (!filename.empty())
				filename = abs_rel(redirect, "./" + filename);
		}
		if (print)
			cout << "--> '" << filename << "' + '" << extension << "'" << endl;

		// upload subrequest
		string subbody = sub.substr(header_end + (4), sub.size() - (header_end + (4)));
		if (subbody.size() >= 2 && subbody.substr(subbody.size() - 2, 2) == "\r\n")
			subbody.erase(subbody.size() - 2, 2);
		if (!subbody.empty() && handlePOSTwrite(filename, extension, subbody, creation) == 201)
			wrote = 1;

		// repeat
		boundary_start = boundary_end;
		boundary_end = body.find(boundary, boundary_start + 1);
	}
	return (200 + wrote);
}

int webserv::handlePOST(Request req, string& creation)
{
	bool print = false;
	if (print)
		req.printRequest();
	string type, fulltype, contentlength, bd(req.getBody());
	map<string, string>	gotHeads = req.getHeaders();
	stringstream ss;
	size_t	cl = bd.size();
	contentlength = map_find(gotHeads, "Content-Length", "");
	if (!contentlength.empty())
	{
		ss << contentlength;
		ss >> cl;
	}
	bool thrust = false;
	if (_settings.find("ClientMaxBodySize") && _settings["ClientMaxBodySize"].getNum() < cl)
	{
		return (413);
		thrust = true;
		cl = _settings["ClientMaxBodySize"].getNum();
	}
	if (!bd.empty() && cl < bd.size())
		bd = bd.substr(0, cl);
	if (bd.empty() || cl == 0)
		return (204);
	fulltype = map_find(gotHeads, "Content-Type", "");
	if (fulltype.empty())
		return (cout << "fulltype" << endl, 415);
	type = find_attribute(fulltype, "");
	// handle special types -> multipart/form-data -> application/x-www-form-urlencoded -> creaExt(type)

	string ext = creaExt(type); // default to .bin
	if (print)
		cout << "type found -> '" << type << "' -> " << ext << endl;
	int code = 415; // default to unsupported media type
	if (cl > 0 && type == "multipart/form-data")
		code = handlePOSTmultipart(fulltype, bd, creation);
	//else if (cl > 0 && (type == "application/x-www-form-urlencoded" || type == "text/plain"))
	else if (cl > 0 && !type.empty())
		code = handlePOSTwrite("", ext, bd, creation);
	else
		return (415);
	/*else if (cl == 0)
		code = 200;*/
	if (thrust && code < 300)
		return (206);
	return (code);
}


int webserv::handleGET(int red)
{
	string truepath = redirect;
	struct stat st;

	if (stat(truepath.c_str(), &st) == 0 && S_ISDIR(st.st_mode)) // NEED CHECKUP
	{
		// cout << "GET found a dir" << endl;
		if ((access(truepath.c_str(), R_OK) != 0 || access(truepath.c_str(), X_OK) != 0) || truepath.find("../") != std::string::npos)
			return (403);
		if (truepath[truepath.size() - 1] != '/')
			truepath += "/";
		_dir = truepath;
		if (_settings.find("index"))
			truepath = abs_rel(truepath, _settings["index"].getStr());
		size_t finder = truepath.find('/');
		if (finder == string::npos || finder > 1 || (finder == 1 && truepath[0] != '.'))
			truepath = "./" + truepath;
		else if (finder == 0)
			truepath = "." + truepath;
		redirect = truepath;
		// cout << "Dir will open '" << _dir << "'\nredirect will open '" << truepath << "'" << endl;
	}
	// checking if file exists
	if (stat(truepath.c_str(), &st) == 0 && S_ISDIR(st.st_mode))
		return (403);
	std::ifstream file(truepath.c_str());
	if (!file) // if not, send 404
		return (404);
	if (red)
		return (301);
	return (200);
}

int webserv::handleDELETE()
{
	string	_path = redirect;
	cout << "Attempt DELETE '" << _path << "'" << endl;
	string safety = "Data/database";
	string filename = _path;
	string mama = filename.substr(0, filename.find_last_of("/"));
	if ((mama.find(safety) == string::npos && mama.find("Data/users/pfp") == string::npos) || filename.find_last_of("/") == filename.size() - 1)
		return (401); // Block non database deletions and directory deletions
	if (access(filename.c_str(), F_OK) != 0)
		return (404);
	if (access(mama.c_str(), W_OK) != 0 || access(mama.c_str(), X_OK) != 0)
		return (403);
	if (std::remove(filename.c_str()))
		return (500);
	return (200);
}

int webserv::handleMETHOD(string method, string expected)
{
	if (method != expected)
		throw ExInvalidConfig();
	return (1);
}

int webserv::handleMETHOD(string method, ConfigC expected)
{
	// ALL return 0 should be replaced by the fixed check_default()
	if (expected.getType() != ConfigC::ARR)
		return (0);
	for (vector<ConfigC>::iterator it = expected.getArr().begin(); it != expected.getArr().end(); it++)
	{
		if (it->getType() != ConfigC::STR)
			return (0);
		if (it->getStr() == method)
			return (1);
	}
	throw ExInvalidConfig();
	return (0);
}

int webserv::handlePATH_cutting(map<string, ConfigC> location, string &_path, string &key)
{
	_settings = location[key];
	bool print = false;
	_location = _path;
	redirect = _path;
	string truepath = ".";
	size_t start = _path[0] == '.';
	size_t end = _path.find('/', start + 1);
	if (print)
		cout << C::rgb(0, 64, 255) << "Will start with\nlocation = '" << _location << "'\naddress = '" << redirect << "'" << C::e << endl;
	while (end != string::npos && end != _path.size() - 1)
	{
		string subpath = _path.substr(start, ++end - start);
		if (print)
			cout << C::r << "'" << subpath << "'" << C::rgb(0, 64, 255);
		key = map_find_first(location, subpath, key);
		bool changed = (key == subpath);
		if (changed && location[key].find("root"))
			subpath = location[key]["root"].getStr();
		else
			subpath = "." + subpath;
		if (changed)
			config_override(_settings, location[key]);
		truepath = abs_rel(truepath, subpath);

		start = end - 1;
		end = _path.find('/', start + 1);
	}
	string subpath = _path.substr(start, _path.size());
	key = map_find_first(location, getExtension(subpath), key);
	key = map_find_first(location, subpath, key);
	bool changed = (key == subpath || key == getExtension(subpath));
	_path = subpath;// last bit of path
	if (print)
		cout << C::r << "'" << subpath << "'" << C::rgb(0, 64, 255) << endl;
	bool red = (changed && location[key].find("redirect"));
	if (red)// redirect aren't protected from infinity
		_location = abs_rel(_location, location[key]["redirect"].getStr());
	if (changed && location[key].find("root"))
		subpath = location[key]["root"].getStr();
	else
		subpath = "." + subpath;
	if (changed)
		config_override(_settings, location[key]);
	truepath = abs_rel(truepath, subpath);

	size_t finder = truepath.find('/');
	if (finder == string::npos || finder > 1 || (finder == 1 && truepath[0] != '.'))
		truepath = "./" + truepath;
	else if (finder == 0)
		truepath = "." + truepath;
	redirect = truepath;
	if (print)
		cout << C::rgb(0, 64, 255) << "Ended with\nlocation = '" << _location << "'\nadress = '" << redirect << "'" << C::e << endl;
	return (red);
}

int webserv::executeMETHOD(Request req, string method, string& creation, bool red)
{
	int code = 0;
	if (method == "GET" || method == "HEAD")
		code = handleGET(red); // onSend() << code << file(path);
	else if (method == "POST")
	{
		/*string toshow = creation;
		creation.clear();*/
		code = handlePOST(req, creation); // file(path) << req.body(); onSend() << code << file(redirect);
		//redirect = toshow;
		if (code >= 400)
			return (code); // error
		if (red) // redirect or nah
			return (303);
		int status = handleGET(red);
		if (status >= 400)
			return (status);
		return (code);
	}
	else if (method == "DELETE")
		code = handleDELETE(); // rm path.file; onSend() << code;
	else
		code = 405;
	return (code);
}

int webserv::handlePATH(Request req, int &retbody)
{
	int code = 0;
	string _path = req.getPath();
	string method = req.getMethod(); // Easy method
	if (method == "HEAD")
		retbody = false;

	//req.printRequest();
	// cout << "\n\n";
	map<string, ConfigC> location = c[getSp()]["Location"].getMap();
	string key = "default";
	bool red = handlePATH_cutting(location, _path, key);
	//cout << "KEY FOUND: '" << key << "'" << endl;

	if (!handleMETHOD(method, _settings["Method"]))
		return (500);

	//_settings.toJson("test.json");
	// hardcoded methods
	string creation;
	if (_settings.find("Cgi") && _settings["Cgi"].getNum() == true && method == "POST")
	{
		cout << "CGI HIT with " << req.getBody().size() << "/" << req.getBuff().size() << endl;
		// return (405);
		redirect = location[key]["Cgi-Path"].getStr();
		cgi topush(req.execPy(m[isock].fd, redirect), m[isock]);
		_cgi.push_back(topush);
		// cout << redirect << "\n";
		return (1);
	}
	else if (_path == "/signup" && handleMETHOD(method, "POST"))
		return (handleSIGNUP("Data/users/", _path, req.getBody()));
	else if (_path == "/login" && handleMETHOD(method, "POST"))
		return (handleLOGIN(req.getBody()));
	else if (_path == "/logout" && handleMETHOD(method, "POST"))
		return (handleLOGOUT(req));
	else if (_path == "/theme-toggle" && handleMETHOD(method, "POST"))
		return (switch_theme(req.getCookies()));
	else if (_path == "/signout" && handleMETHOD(method, "DELETE"))
		return (handleSIGNOUT(req));
	else if (_path == "/Pfp")
    {
        if (method == "POST")
        {
            handleMETHOD(method, "POST");
            User* my_user = session_user_exist();
            if (my_user == NULL)
            {
                redirect = "Data/Login.html";
                _location = "/Login";
                return (handleGET(true));
            }
            if (!access(my_user->getPfp().c_str(), F_OK))
                std::remove(my_user->getPfp().c_str());
            _location = abs_rel(_location, "../");
            creation = "Data/users/pfp/" + my_user->getName();
            code = handlePOST(req, creation);
            if (!creation.empty() && my_user)
            {
                my_user->addToInfo("pfp", creation);
                my_user->save("Data/users/");
            }
            if (code >= 400)
                return (code); // error
            return (303);
        }
        else
        {
            User* my_user = session_user_exist();
            if (my_user == NULL)
            {
                redirect = "Data/Login.html";
                _location = "/Login";
                return (handleGET(true));
            }
            if (my_user->getPfp() != "" && !access(my_user->getPfp().c_str(), F_OK))
                redirect = my_user->getPfp();
            else
            {
                _location = abs_rel(_location, "../");
                red = true;
            }
            if (method == "DELETE")
            {
                handleMETHOD(method, "DELETE");
                if (my_user->delPfp() == 1)
                    return (200);
                my_user->save("Data/users/");
            }
        }
    }
	
	code = executeMETHOD(req, method, creation, red);
	return (code);
}
