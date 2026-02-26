#pragma once

#include "include.h"

class User
{
	private :

	// All info needs to be read from user file
	string	id;
	string	name;
	string	psw;
	bool	remember;
	bool	theme;
//
	public :

	User(string);
	User(const User&);
	User& operator=(const User&);
	~User();

	// Getter
	string	getName();
	string	getPsw();

	// Utility
	void	parse(string);
//
};
