/* #include "include.h"
#include "webserv.hpp"
#include "request.hpp"

int main()
{
	webserv ws("127.0.0.1", "53000");

	std::ifstream request("request.http");
	
	std::ostringstream oss;
	oss << request.rdbuf();

	string content = oss.str();

	char buf[content.size()];

	for (unsigned int i = 0; i < content.size(); i++)
		buf[i] = content[i];
	buf[content.size()] = '\0';

	ws.HTTParse(buf);

	return 0;
}
 */