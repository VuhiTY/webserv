#include "include.h"
#include "webserv.hpp"
#include "request.hpp"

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
	ext = ".png";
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
	string creasave = creation;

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
		creation = creasave;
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
	/*if (cl > 0 && type == "multipart/form-data")
		code = handlePOSTmultipart(fulltype, bd, creation);
	else*/ if (cl > 0 && !type.empty())
		code = handlePOSTwrite("", ext, bd, creation);
	else
		return (415);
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
	string safety = "Data/database";
	string filename = _path;
	string mama = filename.substr(0, filename.find_last_of("/"));
	if (_settings.find("Dirlete"))
	{
		if (_settings["Dirlete"].getNum() == false)
			return (401); // Block non database deletions and directory deletions
	}
	if (access(filename.c_str(), F_OK) != 0)
		return (404);
	if (access(mama.c_str(), W_OK) != 0 || access(mama.c_str(), X_OK) != 0)
		return (403);
	if (std::remove(filename.c_str()))
		return (500);
	return (200);
}

int webserv::executeMETHOD(Request req, string method, string& creation, bool red)
{
	int code = 0;
	if (method == "GET" || method == "HEAD")
		code = handleGET(red); // onSend() << code << file(path);
	else if (method == "POST")
	{
		code = handlePOST(req, creation); // file(path) << req.body(); onSend() << code << file(redirect);
		//redirect = toshow;
		if (code >= 400)
			return (code); // error
		return (302);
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
