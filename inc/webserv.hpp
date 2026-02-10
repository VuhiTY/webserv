
#pragma once
/*#ifndef __WEBSERV_HPP__
#define __WEBSERV_HPP__*/

#include "include.h"
#include "request.hpp"

class webserv
{
	private:

		const string	ipa;
		string			p;
		int				s;
		vector<pollfd>	m;//needs to be an array but but :(
		addrinfo		hints;
		addrinfo		*res;//for the free really
		vector<Request>	_req;


		string HTTParseElement(char*& buf);

	public:

		webserv(const string, string);
		~webserv();

		int		init();
		int		run();
		int		onConnect();
		int		onDisconnect(int);//int is client index
		int		onReceive(int);
		int		onSend(int);

		vector<Request> getRequest();

		void HTTParse(char *buffer);
};

//#endif