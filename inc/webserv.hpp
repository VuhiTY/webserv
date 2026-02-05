/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   webserv.hpp                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nroussel <marvin@42.fr>                    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/02/04 16:24:17 by saqupo            #+#    #+#             */
/*   Updated: 2026/02/05 15:55:30 by nroussel         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#pragma once
#ifndef __WEBSERV_HPP__
#define __WEBSERV_HPP__

#include <poll.h>
#include <stdio.h>
#include <netdb.h>
#include <fcntl.h>
#include <cstring>
#include <signal.h>
#include <dirent.h>
#include <unistd.h>
#include <iostream>
#include <sys/wait.h>
#include <sys/stat.h>
#include <arpa/inet.h>
#include <sys/types.h>
#include <sys/epoll.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <vector>
//#include <set>
// #include <sys/event.h> // ?????

using std::cout;
using std::endl;
using std::string;
using std::vector;
//using std::set;

class webserv
{
	private:

		// const char*	m_ipAddress;
		const string	ipa;
		// int			m_port;
		string			p;
		// int			m_socket;
		int				s;
		// fd_set		m_master;
		vector<pollfd>	m;//needs to be an array but but :(
		addrinfo		hints, *res;//for the free really

	public:

		webserv(const string, string);
		//virtual method init()
		int		init();
		//virtual method run()
		int		run();
		//virtual method send()
		//virtual method receive()
		//virtual method connect()
		//virtual method disconnect()
};

#endif