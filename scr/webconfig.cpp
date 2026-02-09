#include "../inc/webconfig.hpp"
#include<iostream>
#include <cmath>
#include<fstream>
#include<sstream>
#include<string>//flemme de deplacer pour l'instant c tout 

ConfigC::ConfigC() : type(MAP), v(0) {}
ConfigC::ConfigC(TYPE t) : type(t), v(0) {}
ConfigC::ConfigC(const ConfigC& o) : type(o.type), m(o.m), a(o.a), s(o.s), v(o.v) {}
ConfigC& ConfigC::operator==(const ConfigC& o)
{
	if (this != &o)
	{
		type = o.type;
		m = o.m;
		a = o.a;
		s = o.s;
		v = o.v;
	}
	return (*this);
}
ConfigC::~ConfigC() {}

ConfigC&	ConfigC::operator[](string key)	{ return (m[key]); }
ConfigC&	ConfigC::operator[](int key)	{ return (a[key]); }

void					ConfigC::setType(TYPE t)	{ type = t;		}
map<string, ConfigC>&	ConfigC::getMap()			{ return (m);	}
vector<ConfigC>&		ConfigC::getArr()			{ return (a);	}
string&					ConfigC::getStr()			{ return (s);	}
double&					ConfigC::getNum()			{ return (v);	}

//include default path pls
webconfig::webconfig()
{
	std::ostringstream tmp;
	tmp << "data/sys/config.json";
	def_path = tmp.str();
}
webconfig::webconfig(char * p)
{
	std::ostringstream tmp;
	tmp << p;
	def_path = tmp.str();
}
webconfig::~webconfig() {}

void	webconfig::up_path(char * p)
{
	std::ostringstream tmp;
	tmp << p;
	def_path = tmp.str();
}

/*[
  {
    "id": 1,
    "url": "https://example.com/chapter/12",
    "dm": "example.com",
    "src": "https://example.com",
    "title": "Example Series",
    "ch": 12,
    "max": 24,
    "st": 1,
    "note": "Paused halfway, good quality",
    "tag": ["reading", "series", "tech"]
  	},
	{
    "id": 2,
    "url": "https://example.com/chapter/12",
    "dm": "example.com",
    "src": "https://example.com",
    "title": "Example Series 2",
    "ch": 12,
    "max": 24,
    "st": 1,
    "note": "Paused halfway, good quality",
    "tag": ["reading", "series", "tech"]
  }
]*/

int accept(string::iterator& it, char c)
{
	while (*it && std::isspace(*it))
		it++;
	if (*it && *it == c)
	{
		//cout << *it;
		it++;
		return (1);
	}
	return (0);
}

static bool string_to_double(const std::string& s, double& value)
{
	errno = 0;
    std::stringstream ss(s);
    ss >> value;
    if (errno == ERANGE || std::isinf(value))
        return (0);
    return (!ss.fail() && ss.eof());
}

string	webconfig::is_str(string::iterator& it)
{
	if (!accept(it, '\"'))
		throw ExBadChar();
	string	ret;
	while (!accept(it, '\"'))
	{
		if (!*it)
			throw ExBadChar();
		ret.push_back(*it);
		it++;
	}
	if (ret.size() < 1)
		throw ExBadChar();//emptychar
	return (ret);
}

ConfigC webconfig::is_val(string::iterator& it)
{
	ConfigC	val(ConfigC::STR);
	while (*it && std::isspace(*it))
		it++;
	if (!*it)
		throw ExBadChar();
	if (*it == '[' || *it == '{')
		val = is_arr(it);
	else if (*it == '\"')
	{
		val.getStr() = is_str(it);
		//cout << val.getStr() << endl;
	}
	else
	{
		string	num;
		while (*it && std::isdigit(*it))
		{
			num.push_back(*it);
			it++;
		}
		//cout << num << endl;
		val.setType(ConfigC::VAL);
		if (!string_to_double(num, val.getNum()))
			throw ExAccess();//limit really
	}
	return (val);
}

ConfigC	webconfig::is_map(string::iterator& it)
{
	if (!accept(it, '{'))
		throw ExBadChar();
	//cout << "\n";
	ConfigC ret(ConfigC::MAP);
	map<string, ConfigC> m;
	while (*it)
	{
		string	key = is_str(it);
		//cout << key;
		if (!accept(it, ':'))
			throw ExBadChar();
		m[key] = is_val(it);
		if (!accept(it, ','))
			break ;
	}
	if (!accept(it, '}'))
		throw ExBadChar();
	ret.getMap() = m;
	return (ret);
}

ConfigC	webconfig::is_arr(string::iterator& it)
{
	if (!accept(it, '['))
		return (is_map(it));
	//cout << "\n";
	ConfigC	ret;
	ret.setType(ConfigC::ARR);
	vector<ConfigC> v;
	while (*it)
	{
		v.push_back(is_val(it));
		if (!accept(it, ','))
			break ;
	}
	if (!accept(it, ']'))
		throw ExBadChar();
	ret.getArr() = v;
	return (ret);
}

ConfigC	webconfig::parse(int& ret)
{
	ConfigC	data(ConfigC::MAP);
	string::iterator	it;
	//verify acces, open file, read all, store in map, sufficient info?
	try
	{
		if (0 > access(def_path.c_str(), R_OK))
			throw ExAccess();//config file unaccessible
		int fd = open(def_path.c_str(), O_RDONLY);
		if (0 > fd)
			throw ExAccess();
		std::ifstream f(def_path.c_str()); 
		std::string content;
		if (f)
		{
			std::ostringstream ss;
			// Read entire file into stringstream
			ss<<f.rdbuf();
			// Convert to string
			content = ss.str();
			//cout << content << endl;
		}
		it = content.begin();
		data = is_arr(it);
		cout << "Successful config file" << endl;
		ret = 0;
	}
	catch (std::exception& e)
	{
		cerr << e.what();
		if (*it)
			cerr << " " << *it;
		cerr << endl;
		ret = 1;
	}
	return (data);
}