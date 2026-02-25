#pragma once

#include "include.h"

class User
{
	private :

	// All info needs to be read from user file
	string	id;
	string	name;
	bool	theme;
//
	public :

	User();
	User(const User&);
	User& operator=(const User&);
	~User();
//
};
