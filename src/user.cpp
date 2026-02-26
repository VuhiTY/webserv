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
User::User()
{
	string characters = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789";
	for (int k = 0; k < 10; k++)
		id.push_back(characters[roulette() % characters.size()]);
	name = "User_" + id;
	theme = roulette() % 2;
	//cout << name << endl;
}
// copy constructor
User::User(const User& o) : id(o.id), name(o.name), theme(o.theme) {}
User& User::operator=(const User& o)
{
	if (this != &o)
	{
		id = o.id;
		name = o.name;
		theme = o.theme;
	}
	//cout << name << endl;
	return (*this);
}
// destructor
User::~User() {}
//#include "include.h"

user(string body)
{
	// setting username
	int i = 0;
	while (body[i] == "uname="[i])
		i++;

	while (body[i] != '&')
	{
		name += body[i];
		i++;
	}
	i++;
	
	// setting password
	int j = 0;
	while (body[i] == "psw="[j])
	{
		i++;
		j++;
	}

	while (body[i] && body[i] != '&')
	{
		psw += body[i];
		i++;
	}

	// setting remember mode
	if (!body[i])
		remember = false;
	else
		remember = true;
}
