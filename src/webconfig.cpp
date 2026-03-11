#include "../inc/webconfig.hpp"

ConfigC::ConfigC() : type(MAP), v(0) {}
ConfigC::ConfigC(TYPE t) : type(t), v(0) {}
ConfigC::ConfigC(const ConfigC& o) : type(o.type), m(o.m), a(o.a), s(o.s), v(o.v) {}
ConfigC& ConfigC::operator=(const ConfigC& o)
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

ConfigC&	ConfigC::operator[](string key)	{ return (m[key]); } //quick use can segfault
ConfigC&	ConfigC::operator[](int key)	{ return (a[key]); }
bool		ConfigC::operator==(const ConfigC& o) const
{
	if (type != o.type)
		return (0);
	switch (type)
	{
		case MAP:
		if (m == o.m)
			return (1);
		return (0);
		case ARR:
		if (a == o.a)
			return (1);
		return (0);
		case STR:
		if (s == o.s)
			return (1);
		return (0);
		case VAL:
		if (v == o.v)
			return (1);
		return (0);
	}
	return (0);
}

void					ConfigC::setType(TYPE t)	{ type = t;		}
ConfigC::TYPE			ConfigC::getType()			{ return (type);}
map<string, ConfigC>&	ConfigC::getMap()			{ return (m);	} //NON CONST!!!
vector<ConfigC>&		ConfigC::getArr()			{ return (a);	}
string&					ConfigC::getStr()			{ return (s);	}
double&					ConfigC::getNum()			{ return (v);	}

template<>
double& ConfigC::get<double>()
{
	if (this->getType() != ConfigC::VAL)
		throw ExWrongVal();
	return this->getNum();
}
template<>
string& ConfigC::get<string>()
{
	if (this->getType() != ConfigC::STR)
		throw ExWrongVal();
	return this->getStr();
}
template<>
vector<ConfigC>& ConfigC::get<vector<ConfigC> >()
{
	if (this->getType() != ConfigC::ARR)
		throw ExWrongVal();
	return this->getArr();
}
template<>
map<string, ConfigC>& ConfigC::get<map<string, ConfigC> >()
{
	if (this->getType() != ConfigC::MAP)
		throw ExWrongVal();
	return this->getMap();
}

//include default path pls
webconfig::webconfig()
{
	std::ostringstream tmp;
	tmp << "Data/sys/config.json";
	def_path = tmp.str();
}
webconfig::webconfig(char * p)
{
	std::ostringstream tmp;
	tmp << p;
	def_path = tmp.str();
}
webconfig::~webconfig() {}

void	webconfig::up_path(const char * p)
{
	std::ostringstream tmp;
	tmp << p;
	def_path = tmp.str();
}

static int accept(string::iterator& it, string::iterator& end, char c)
{
	while (it != end && std::isspace(*it))
		it++;
	if (it != end && *it == c)
	{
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

string	webconfig::is_str(string::iterator& it, string::iterator& end)
{
	if (!accept(it, end, '\"'))
		throw ExBadChar();

	string	ret;
	while (*it != '\"')
	{
		if (it == end)
			throw ExBadChar();
		ret.push_back(*it);
		it++;
	}
	it++;
	if (ret.empty())
	{
		it = end;
		throw ExEmpty();//emptychar
	}

	return (ret);
}

ConfigC webconfig::is_val(string::iterator& it, string::iterator& end)
{
	while (it != end && std::isspace(*it))
		it++;
	if (it == end)
		throw ExBadChar();

	ConfigC	val(ConfigC::STR);
	if (*it == '[' || *it == '{')
		val = is_arr(it, end);
	else if (*it == '\"')
		val.getStr() = is_str(it, end);
	else
	{
		val.setType(ConfigC::VAL);
		string	num;
		while (it != end && std::isdigit(*it))
		{
			num.push_back(*it);
			it++;
		}
		string	sbool("false");
		for (int i = 0; i <= 1; i++)
		{
			if (!num.empty())
				break ;
			for (string::iterator check = sbool.begin(); check != sbool.end() ; check++)
			{
				if (!accept(it, end, *check))
					break ;
				num.push_back(*check);
			}
			if (num == sbool)
			{
				num.clear();
				num.push_back(i + '0');
			}
			else if (!num.empty())
				throw ExBadChar();
			sbool.clear();
			sbool.append("true");
		}
		if (!string_to_double(num, val.getNum()))
		{
			it = end;
			throw ExEmpty();//limit really
		}
	}
	return (val);
}

ConfigC	webconfig::is_map(string::iterator& it, string::iterator& end)
{
	if (!accept(it, end, '{'))
		throw ExBadChar();

	ConfigC ret(ConfigC::MAP);
	map<string, ConfigC> m;
	while (it != end)
	{
		string	key = is_str(it, end);
		if (!accept(it, end, ':'))
			throw ExBadChar();
		m[key] = is_val(it, end);

		if (!accept(it, end, ','))
			break ;
	}
	if (!accept(it, end, '}'))
		throw ExBadChar();

	ret.getMap() = m;
	return (ret);
}

ConfigC	webconfig::is_arr(string::iterator& it, string::iterator& end)
{
	if (!accept(it, end, '['))
		return (is_map(it, end));

	ConfigC	ret;
	ret.setType(ConfigC::ARR);

	vector<ConfigC> v;
	while (it != end)
	{
		v.push_back(is_val(it, end));
		if (!accept(it, end, ','))
			break ;
	}
	if (!accept(it, end, ']'))
		throw ExBadChar();

	ret.getArr() = v;
	return (ret);
}

ConfigC	webconfig::parse(int* ret)
{
	ConfigC	data(ConfigC::MAP);
	std::string content;
	string::iterator	it = content.begin();
	string::iterator	end = content.end();
	//verify acces, open file, read all, store in map, sufficient info?
	try
	{
		if (0 > access(def_path.c_str(), R_OK))
			throw ExAccess(); //config file unaccessible
		int fd = open(def_path.c_str(), O_RDONLY);
		if (0 > fd)
			throw ExAccess();
		std::ifstream f(def_path.c_str()); 
		//std::string content;
		if (f)
		{
			std::ostringstream ss;
			ss<<f.rdbuf();
			content = ss.str();
		}
		close(fd);
		it = content.begin();
		end = content.end();
		data = is_arr(it, end);
		// cout << "Successful config file" << endl;
		if (ret)
			*ret = 0;
	}
	catch (std::exception& e)
	{
		if (ret)
		{
			cerr << e.what();
			if (it != end)
				cerr << " " << *it;
			cerr << endl;
			*ret = 1;
		}
	}
	return (data);
}