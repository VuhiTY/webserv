#pragma once

#include "include.h"

#define CGI_LIFETIME 60
//100'000'000 take ~30 under heavy stress

class cgi
{
	private:
		pid_t _pid;
		time_t _startTime;
		double _lifeTime;
		pollfd _sock;
	
	public:
		bool timeout();

		void setPid(pid_t);
		void setSock(pollfd);
		void setStart();

		pid_t getPid();
		pollfd getSock();
		time_t getStart();

		cgi(pid_t pid, pollfd sock);
};
