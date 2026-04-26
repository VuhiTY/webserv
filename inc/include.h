#pragma once

#include <map>
#include <ctime>
#include <cmath>
#include <vector>
#include <cerrno>
#include <poll.h>
#include <stdio.h>
#include <netdb.h>
#include <fcntl.h>
#include <cstdlib>
#include <cstring>
#include <string>
#include <fstream>
#include <sstream>
#include <iostream>
#include <signal.h>
#include <dirent.h>
#include <unistd.h>
#include <exception>
#include <limits>
#include <sys/poll.h>
#include <sys/wait.h>
#include <sys/stat.h>
#include <arpa/inet.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/select.h>
#include "../Color/Color.hpp"

using std::cout;
using std::cerr;
using std::endl;
using std::string;
using std::vector;
using std::map;
using std::exception;
using std::ostringstream;
using std::time_t;
using std::stringstream;

int		ft_strlen(char *s);
bool	isHex(char);
string	encodeming(string s);
string	desencodeming(string s);
string	percentDecoder(string);
string	getExtension(string file);
string	creaType(string x);
string	creaExt(string type);
string	find_attribute(string list, string tofind);
string	abs_rel(string ogpath, string newpath);
string	map_find(map<string, string>, string tofind, string todef);// quick find with default
