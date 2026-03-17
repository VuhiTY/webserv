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
	for (int k = 0; k < 10; k++)
		id.push_back(characters[roulette() % characters.size()]);// Base64 name pls
	theme = 0;
	parse(body);
	// cout << (int)remember << " " << name << " : " << psw << endl;
}
// copy constructor
User::User(const User& o) : id(o.id), name(o.name), psw(o.psw), remember(o.remember), theme(o.theme) {}
User& User::operator=(const User& o)
{
	if (this != &o)
	{
		id = o.id;
		name = o.name;
		psw = o.psw;
		remember = o.remember;
		theme = o.theme;
	}
	//cout << name << endl;
	return (*this);
}

// ConfigC constructor
User::User(ConfigC& c) : name(c["uname"].get<string>()), psw(c["psw"].get<string>()), remember(c["remember"].get<double>()), theme(c["theme"].get<double>()) {}

// destructor
User::~User() {}

// Setter
void	User::setRemember(bool r)
{
	remember = r;
}

bool	User::toggleTheme()
{
	theme = !theme;
	return (theme);
}

// Getter
string	User::getId()
{
	return (id);
}

string	User::getName()
{
	return (name);
}

string	User::getPsw()
{
	return (psw);
}

bool	User::getRemember()
{
	return (remember);
}

bool	User::getTheme()
{
	return (theme);
}


bool User::operator==(const User& o)
{
	if (name == o.name)
		return (true);
	return (false);
}

bool User::operator!=(const User& o)
{
	if (name != o.name)
		return (true);
	return (false);
}

void	User::parse(string body)
{
	size_t i = 0;

	// Username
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

	// Password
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
	// setting remember mode
	i = body.find("remember=");
	if (i == body.npos)
		remember = false;
	else
		remember = true;
}

int User::save()
{
	string file("Data/users/" + encodeming(name) + ".json");
	std::ofstream new_file(file.c_str());
	if (!new_file.is_open())
		return (500);
	new_file << "{" << endl;

	new_file << "\t\"uname\": \"" << name << "\"," << endl;
	new_file << "\t\"psw\": \"" << psw << "\"," << endl;
	if (remember == 1)
		new_file << "\t\"remember\": true," << endl; 
	else
		new_file << "\t\"remember\": false," << endl;
	if (theme == 1)
		new_file << "\t\"theme\": true" << endl; 
	else
		new_file << "\t\"theme\": false" << endl; // proobably change smt at some point

	new_file << "}" << endl;
	new_file.close();
	return (200);
}
