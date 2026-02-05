/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   webserv.hpp                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: saqupo <saqupo@student.42.fr>              +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/02/04 16:24:17 by saqupo            #+#    #+#             */
/*   Updated: 2026/02/05 11:49:33 by saqupo           ###   ########.fr       */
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
// #include <sys/event.h> // ??????

using std::cout;
using std::endl;
using std::string;

class webserv {

private:

	// const char*	m_ipAddress;
	// int			m_port;
	// int			m_socket;
	// fd_set		m_master;

public:

	//virtual method run()
	//virtual method init()
	//virtual method send()
	//virtual method receive()
	//virtual method connect()
	//virtual method disconnect()
	
};

#endif