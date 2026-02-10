#include "include.h"
#include "webserv.hpp"
#include "request.hpp"

int	main(int ac, char **av)// D:< *stab stab*
{
	(void)av;
	if (ac < 2)
		cout << "No config file -> default path" << endl;
	webserv	serv("0.0.0.0", "54000");//handle errors with exceptions ?
	if (serv.init())
		return (1);
	serv.run();
	return (0);
}
