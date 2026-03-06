#pragma once

#include "include.h"
#include "user.hpp"

class	Session
{
	private :

	string			id;
	User			*usr;
	bool			setc;// set-cookie
	vector<string>	cookie;
//
	public :

	// Constructors
	Session(User*);
	Session(const Session&);
	Session& operator=(const Session&);
	~Session();

	// Getter
	User*	getUser();
	string	getId();
	string	getSetC();
	void	upCookie(vector<string>&);
//
};
