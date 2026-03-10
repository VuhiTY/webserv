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
Session::Session(User* user) : usr(user)
{
	setc = false;
	string characters = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789";
	for (int k = 0; k < 10; k++)
		id.push_back(characters[roulette() % characters.size()]);
	if (!usr)
		return ;
	setc = true;
	cookie.push_back("sessionId=" + id);
	if (usr->getTheme())
		cookie.push_back("theme=dark");
	//cout << id << " : " << usr << endl;
}
// copy constructor
Session::Session(const Session& o) : id(o.id), usr(o.usr), cookie(o.cookie) {setc = o.setc;}
Session& Session::operator=(const Session& o)
{
	if (this != &o)
	{
		id = o.id;
		usr = o.usr;
		cookie = o.cookie;
		setc = o.setc;
	}
	//cout << id << " : " << usr << endl;
	return (*this);
}
// destructor
Session::~Session() {}

// Getter
User*	Session::getUser()
{
	return (usr);
}

string	Session::getId()
{
	return (id);
}

string	Session::getSetC()
{
	setc = !setc;
	if (!setc)
		return ("Set-Cookie: ");
	return ("Cookie: ");
}

void	Session::upCookie(vector<string>& v)
{
	for (size_t i = 0; i < cookie.size(); i++)
		v.push_back(cookie[i]);
	cookie = v;
}