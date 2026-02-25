#pragma once

#include "include.h"
#include "user.hpp"

class	Session
{
	private :

	string	id;
	string	usr;// temporary
	//user	usr;
//
	public :

	// Constructors
	Session(string&);
	Session(const Session&);
	Session& operator=(const Session&);
	~Session();

	// Getter
	string	getId();
//
};
