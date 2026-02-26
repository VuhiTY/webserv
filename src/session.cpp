#include "session.hpp"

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
Session::Session(User& user) : usr(user)
{
	string characters = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789";
	for (int k = 0; k < 10; k++)
		id.push_back(characters[roulette() % characters.size()]);
	//cout << id << " : " << usr << endl;
}
// copy constructor
Session::Session(const Session& o) : id(o.id), usr(o.usr) {}
Session& Session::operator=(const Session& o)
{
	if (this != &o)
	{
		id = o.id;
		usr = o.usr;// make sure usr operator sends back reference
	}
	//cout << id << " : " << usr << endl;
	return (*this);
}
// destructor
Session::~Session() {}

// Getter
User&	Session::getUser()
{
	return (usr);
}

string	Session::getId()
{
	return (id);
}