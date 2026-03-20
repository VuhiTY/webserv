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

	cout << path << endl;
	if (path.find("../") != string::npos)
		throw std::runtime_error("What are you trying to do little thief");
	if (path[0] == '/')
		path.insert(path.begin(), '.');
	cout << path << endl;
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