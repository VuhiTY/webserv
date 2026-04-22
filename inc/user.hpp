#pragma once

#include "include.h"
#include "webconfig.hpp"

class User
{
	private :

	// All info needs to be read from user file
	/*string	id;// Based64 name really
	string	name;
	string	psw;
	bool	remember;
	bool	theme;*/
	ConfigC	info;// Info
//
	public :

	User(string);
	User(ConfigC);
	User(const User&);
	User& operator=(const User&);
	~User();

	// Setter
	void	setRemember(bool);
	bool	toggleTheme();
	// Getter
	string	getId();
	string	getName();
	string	getPsw();
	bool	getRemember();
	bool	getTheme();

	// Over
	// void operator*=(const User&);
	bool operator==(const User&);
	bool operator!=(const User&);

	// Utility
	string	getPfp();
	int		delPfp();
	void	parse(string);
	int		save(string);
	string	ppMaker();
	void	addToInfo(string s1, string s2);
//
};
