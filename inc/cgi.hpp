#pragma once

#include "include.h"

#define CGI_LIFETIME 1

class cgi
{
	private:
		pid_t _pid;
		time_t _startTime;
		double _lifeTime;
	
	public:
		bool timeout();

		void setPid(pid_t);
		void setStart();

		pid_t getPid();
		time_t getStart();

		cgi(pid_t pid);
};
