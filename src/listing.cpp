#include "webserv.hpp"

//vector<fileInfos>	f = fileInfosFinder("/Data"); 

vector<fileInfos>	webserv::fileInfosFinder(string path) // change void by the correct thingie
{
	DIR					*dir;
	fileInfos			cur;
	vector<fileInfos>	ret;
	string				fp;
	struct dirent		*dirThingie;
	struct stat			statThingie;

	if (path.find("../") != string::npos)
		throw std::runtime_error("What are you trying to do you little thief");
	if (path[0] == '/')
		path.insert(path.begin(), '.');
	dir = opendir(path.c_str());
	if (!dir)
		throw std::runtime_error("Error with opendir");
	dirThingie = readdir(dir);
	while (dirThingie)
	{
		cur.setPath(dirThingie->d_name);
		fp = path + "/" + cur.getPath();
		if (!stat(fp.c_str(), &statThingie)) // trying to open file
		{
			cur.setSize(statThingie.st_size);
			cur.setDih(S_ISDIR(statThingie.st_mode));
		}
		else
		{
			cur.setSize(0);
			cur.setDih(false);
		}
		ret.push_back(cur);
		dirThingie = readdir(dir);
	}
	closedir(dir);
	return (ret);
}


string webserv::pathing(string path, string name, bool dih)
{
	string ret;
	(void)dih;

	if (path[path.size() - 1] == '/')
		ret = name;
	else
		ret = "/" + name;
	if (dih && ret[ret.size() - 1] != '/')
		ret += '/';
	// cout << name << endl;
	if (name == ".")
		ret = "./";
	else if (name == "..")
	{
		// cout << path << endl;
		// size_t lastSlash = path.rfind('/');
		// if (path == "./Data/")
		// 	_dir = "./";
		// if (lastSlash != std::string::npos && lastSlash > 1)
		// {
		// 	ret = path.substr(0, lastSlash);
		// 	lastSlash = ret.rfind('/');
		// 	ret = "." + path.substr(0, lastSlash + 1);
		// }
		// else
			ret = "../";
		// cout << ret << endl << "------------------------" << endl;
	}
	// cout << ret << endl;
	return (ret);
}


// static string pathing(string path, string name, bool dih)
// {
// 	string ret;

// 	if (path[path.size() - 1] == '/')
// 		ret = path + name;
// 	else
// 		ret = path + "/" + name;
// 	if (dih && ret[ret.size() - 1] != '/')
// 		ret += '/';
// 	if (name == ".")
// 		ret = path;
// 	else if (name == "..")
// 	{
// 		size_t lastSlash = path.rfind('/');
// 		if (lastSlash != std::string::npos && lastSlash > 0)
// 			ret = path.substr(0, lastSlash);
// 		else
// 			ret = "/";
// 	}
// 	// cout << ret << endl;
// 	return (ret);
// }

string	webserv::listing(string path)
{
	stringstream				ss;
	vector<fileInfos>			fi = fileInfosFinder(path);
	ss << "<table class=\"listingTEMPLATE\">\n<tr>\n<th>Name</th>\n<th>Size</th>\n";
	for (size_t k = 0; k < fi.size(); k++)
		ss << "<tr><td><a href=\"" << pathing(path, fi[k].getPath(), fi[k].getDih()) << "\">" << fi[k].getPath() << (fi[k].getDih() ? "/ " : " ") << "</a></td><td>" << fi[k].getSize() * 0.00125 << "kb</td></tr>\n";
	ss << "</table>\n";
	// cout << ss.str() << endl;
	return (ss.str());
}