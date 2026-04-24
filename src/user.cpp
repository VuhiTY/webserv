#include "user.hpp"

static int	roulette(void)
{
	int	static	hehe = 0;
    srand(static_cast<unsigned>(time(0) + hehe));
    hehe += 1;
	if (hehe >= 10000)
		hehe = 0;
	return ((rand()));
}

// default constructor
User::User(string body)
{
	string characters = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789";
	string	id;
	for (int k = 0; k < 10; k++)
		id.push_back(characters[roulette() % characters.size()]);// Base64 name pls
	info["id"].setType(ConfigC::STR);
	info["id"].getStr() = id;
	ConfigC	theme(ConfigC::VAL);
	theme.getNum() = 0;
	info["theme"] = theme;
	parse(body);
	// cout << (int)info["remember"].getNum() << " " << info["name"].getStr() << " : " << info["psw"].getStr() << endl;
}
User::User(ConfigC ninfo) : info(ninfo) {}
// copy constructor
User::User(const User& o) : info(o.info) {}
User& User::operator=(const User& o)
{
	if (this != &o)
		info = o.info;
	return (*this);
}

// destructor
User::~User() {}

// Setter
void	User::setRemember(bool r)
{
	info["remember"].getNum() = r;
}

bool	User::toggleTheme()
{
	info["theme"].getNum() = !info["theme"].getNum();
	return (info["theme"].getNum());
}

// Getter
string	User::getId()
{
	return (info["id"].getStr());
}

string	User::getName()
{
	return (info["name"].getStr());
}

string	User::getPsw()
{
	return (info["psw"].getStr());
}

bool	User::getRemember()
{
	return (info["remember"].getNum());
}

bool	User::getTheme()
{
	return (info["theme"].getNum());
}


bool User::operator==(const User& o)
{
	map<string, ConfigC> ma = o.info.getcMap();
	string oname = ma["name"].getStr();
	if (info["name"].getStr() == oname)
		return (true);
	return (false);
}

bool User::operator!=(const User& o)
{
	map<string, ConfigC> ma = o.info.getcMap();
	string oname = ma["name"].getStr();
	if (info["name"].getStr() != oname)
		return (true);
	return (false);
}

string    User::getPfp()
{
    if (info.find("pfp"))
        return (info["pfp"].getStr());
    return ("");
}

int    User::delPfp()
{
    if (info.find("pfp"))
    {
        info.getMap().erase("pfp");
        return (0);
    }
    return (1);
}

void	User::parse(string body)
{
	size_t i = 0;

	// Username
	string name;
	i = body.find("uname=");
	if (i == body.npos) // shouldnt ever happen
		name = "default";
	else
	{
		i += 6; // setting it after the =
		while (body[i] && !std::isspace(body[i]) && body[i] != '&')
		{
			name += body[i];
			i++;
		}
	}
	info["name"].setType(ConfigC::STR);
	info["name"].getStr() = name;

	// Password
	string psw;
	i = body.find("psw=");
	if (i == body.npos) // shouldnt ever happen
		psw = "default";
	else
	{
		i += 4; // setting it after the =
		while (body[i] && !std::isspace(body[i]) && body[i] != '&')
		{
			psw += body[i];
			i++;
		}
	}
	info["psw"].setType(ConfigC::STR);
	info["psw"].getStr() = psw;

	// setting remember mode
	ConfigC remember(ConfigC::VAL);
	i = body.find("remember=");
	if (body[i + 9] == 'n')
		remember.getNum() = false;
	else
		remember.getNum() = true;
	info["remember"] = remember;
}

int	User::save(string dir)
{
	string file = encodeming(info["name"].getStr()) + ".json";
	if (dir[dir.size() - 1] != '/')
		dir.push_back('/');
	return (info.toJson(dir + file));
}

string	User::ppMaker()
{
	string					ret = "<img id=\"pfp\" class=\"pfp\" src=\"/";
	map<string, ConfigC>	mama = info.getMap();

	if (mama.find("pfp") == mama.end())
		ret += "favicon.ico";
	else
	{
		std::ifstream	file(info["pfp"].getStr().c_str());
		if (!file)
			ret += "favicon.ico";
		else
			ret += info["pfp"].getStr();
	}
	ret += "\">";
	// ret += "<div class=\"locked\">\n<div class=\"private\">\n<table class=\"methods\"><tr>\\n<td><form method=\"POST\" action=\"./Pfp\" enctype=\"multipart/form-data\" class=\"post-form\">\n<label for=\"file2\" class=\"post\">POST</label>\n<input type=\"file\" id=\"file2\" name=\"file\" hidden accept=\"image/*\">\n<button type=\"submit\" class=\"post-submit\">Send</button>\n</form></td>\n<td><div class=\"get\">\n<a href=\"./Pfp\" id=\"listing_method_get2\" />\n<label for=\"listing_method_get2\">GET</label>\n</div></td>\n<td><div class=\"delete\">\n<button action=\"./Pfp\" id=\"listing_method_del2\" />\n<label for=\"listing_method_del2\">DELETE</label>\n</div></td>\n</tr></table>\n</div>\n</div>\n<script>\ndocument.getElementById(\"listing_method_del2\").addEventListener(\"click\", function() {\nfetch(\"./Pfp\", {\nmethod: \"DELETE\"\n})\n.then(response => {\nif (!response.ok) {\nthrow new Error(\"Erreur HTTP \" + response.status);\n}\n})\n.then(data => {\nconsole.log(\"Réponse serveur :\", data);\nwindow.location.reload();\n})\n.catch(error => {\nconsole.error(\"Erreur :\", error);\nwindow.location.href = \"/Login\"\n});\n});\n</script>";
	return (ret);
}

void	User::addToInfo(string s1, string s2) //i knoW im supposed to put a configc instead of s2 but UUUUUUUUUUGHHHHHHHHHHH
{
	info[s1].setType(ConfigC::STR);
	info[s1].getStr() = s2;
}
