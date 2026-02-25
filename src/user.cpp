#include "user.hpp"
#include "include.h"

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
