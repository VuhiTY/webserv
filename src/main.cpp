#include "include.h"
#include "webserv.hpp"
#include "request.hpp"

int	main(int ac, char **av) // D:< *stab stab*
{
	webconfig	parser; //.json => map<string, string>

	if (ac < 2)
		cout << "No config file -> default path" << endl;
	else
		parser.up_path(av[1]);

	int err = 0;
	ConfigC config = parser.parse(err);
	if (err)
		return (err);
	//return (0);
	(void)config;

	webserv	serv(config); //should run as many init as config has ports
	serv.run();
	return (0);
}
