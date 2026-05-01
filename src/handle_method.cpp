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

/*int webserv::handlePOSTwrite(Minireq& mnr, string& creation)
{
	string filename = abs_rel(redirect, "./" + mnr.getFilename());
	string ext = mnr.getExt();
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

	//cout << "writing POST in " << path << endl;
	int err = std::rename(mnr.getId().c_str(), path.c_str());
	if (err != 0)
		return (500);
	creation = path;
	return (201);
}*/

int webserv::handlePOSTwrite(string filename, string ext, bool rename, string file_data, string& creation)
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

	//cout << "writing POST in " << path << endl;
	if (rename)
	{
		//cout << "rename POST in " << path << endl;
		int err = std::rename(file_data.c_str(), path.c_str());
		if (err != 0)
			return (500);
		creation = path;
		return (201);
	}
	//cout << "writing POST in " << path << endl;
	std::ofstream new_file(path.c_str(), std::ios::binary); // always open in binary for safety
	if (!new_file.is_open())
		return 500;
	new_file.write(file_data.data(), file_data.size());
	new_file.close();
	creation = path;
	return (201);
}

int webserv::handlePOST(Request& req, string& creation)
{
	bool print = false;
	if (print)
		req.printRequest();
	map<string, string>	gotHeads = req.getHeaders();
	string type, fulltype, contentlength;
	fulltype = map_find(gotHeads, "Content-Type", "");
	if (fulltype.empty())
		return (cout << "fulltype" << endl, 415);
	type = find_attribute(fulltype, "");
	// handle special types -> multipart/form-data -> application/x-www-form-urlencoded -> creaExt(type)

	string ext = creaExt(type); // default to .bin
	if (print)
		cout << "type found -> '" << type << "' -> " << ext << endl;
	int code = 415; // default to unsupported media type
	if (req.isMultipart())
	{
		//cycle through minireq and print each
		string save = creation;
		vector<Minireq> mnr = req.getMinireq();
		for (vector<Minireq>::iterator it = mnr.begin(); it != mnr.end(); it++)
		{
			creation = save;
			//code = handlePOSTmultipart(fulltype, bd, creation);
			if (_settings.find("ClientMaxBodySize") && it->size() > _settings["ClientMaxBodySize"].getNum())
			{
				code = 413;
				continue ;
			}
			if (it->size() == 0)
			{
				code = 204;
				continue ;
			}
			string bd(it->getBody());
			if (bd.empty())
			//	code = handlePOSTwrite(*it, creation);
				code = handlePOSTwrite(abs_rel(redirect, "./" + it->getFilename()), it->getExt(), 1, it->getId(), creation);
			else
				code = handlePOSTwrite(abs_rel(redirect, "./" + it->getFilename()), it->getExt(), 0, it->getBody(), creation);
		}
		return (code);
	}
	if (req.getFd() != -1)// ADD BACK AFTER MERGE PLS
		return (cout << req.getFdin() << endl, handlePOSTwrite("", ext, 1, req.getIdin(), creation));
	string bd(req.getBody());
	if (_settings.find("ClientMaxBodySize") && bd.size() > _settings["ClientMaxBodySize"].getNum())
		return (413);
	if (bd.empty())
		return (204);
	code = handlePOSTwrite("", ext, 0, bd, creation);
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

int webserv::executeMETHOD(Request& req, string method, string& creation, bool red)
{
	int code = 0;
	if (method == "GET" || method == "HEAD")
		code = handleGET(red); // onSend() << code << file(path);
	else if (method == "POST")
	{
		code = handlePOST(req, creation); // file(path) << req.body(); onSend() << code << file(redirect);
		if (code >= 400)
			return (code); // error
		/*int status = handleGET(red);
		if (status >= 400)
			return (status);*/
		return (302);
	}
	else if (method == "DELETE")
		code = handleDELETE(); // rm path.file; onSend() << code;
	else
		code = 405;
	return (code);
}
