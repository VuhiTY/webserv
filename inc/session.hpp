#pragma once

#include "include.h"
#include "user.hpp"

class	Session
{
	private :

	string	id;
	User	usr;// temporary
	//user	usr;
//
	public :

	// Constructors
	Session(User&);
	Session(const Session&);
	Session& operator=(const Session&);
	~Session();

	// Getter
	User&	getUser();
	string	getId();
//
};
