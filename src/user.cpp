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
	cout << (int)remember << " " << name << " : " << psw << endl;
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
// destructor
User::~User() {}

// Setter
void	User::setRemember(bool r)
{
	remember = r;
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
	int i = 0;

	// Username
	while (body[i] && body[i] != '=')
		i++;
	while (body[++i] && body[i] != '&')
		name += body[i];

	// Password
	while (body[i] && body[i] != '=')
		i++;
	while (body[++i] && body[i] != '&')
		psw += body[i];

	// setting remember mode
	if (!body[i])
		remember = false;
	else
		remember = true;
}
