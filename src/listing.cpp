#include "webserv.hpp"

//vector<fileInfos>	f = fileInfosFinder("/Data"); 

map<string, fileInfos>	webserv::fileInfosFinder(string path) // change void by the correct thingie
{
	DIR					*dir;
	fileInfos			cur;
	map<string, fileInfos>	ret;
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
		ret[cur.getPath()] = cur;
		dirThingie = readdir(dir);
	}
	closedir(dir);
	return (ret);
}


static string pathing(string dirpath, string file, bool dih, bool rel)
{
	if (rel)
		dirpath = "./";
	if (rel && (file == "." || file == ".."))
		return (file + "/");
	if (file == ".")
		return (dirpath);
	if (file == "..")
	{
		size_t ending = dirpath.find_last_of('/', dirpath.size() - 2);
		if (ending == string::npos)
			return (dirpath);
		return (dirpath.substr(0, ending + 1));
	}
	if (dih && file[file.size() - 1] != '/')
		file += '/';
	return (dirpath + file);
}

string	webserv::listing(string path)
{
	bool rel = false;// relative pathing is recommended
	cout << "DIR=" << path;
	stringstream				ss;
	// vector<fileInfos>			fi;
	map<string, fileInfos>		fn;
	try { fn = fileInfosFinder(path); }
	catch (...) { return (""); }
	string dir = _location;
	ss << "<table class=\"listingTEMPLATE\">\n<tr>\n<th>Name</th>\n<th>Size</th>\n";
	/*for (size_t k = 0; k < fi.size(); k++)
		fn[fi[k].getPath()] = fi[k];*/
	for (map<string, fileInfos>::iterator it = fn.begin(); it != fn.end(); it++)
	{
		string src = pathing(dir, it->second.getPath(), it->second.getDih(), rel);
		// cout << "table:" << src << endl;
		ss << "<tr><td><a href=\"";
		/*if (src != "./" && src != "../")
			src = dir + src;*/
		ss << src << "\">" << it->second.getPath() << (it->second.getDih() ? "/ " : " ") << "</a></td><td>" << it->second.getSize() * 0.00125 << "kb</td></tr>\n";
	}
	ss << "</table>\n";
	// cout << ss.str() << endl;
	return (ss.str());
}