#pragma once

#include <fstream>
#include <vector>
#include <map>
#include <cerrno>
#include <poll.h>
#include <stdio.h>
#include <netdb.h>
#include <fcntl.h>
#include <cstring>
#include <sstream>
#include <signal.h>
#include <dirent.h>
#include <unistd.h>
#include <iostream>
#include <sys/wait.h>
#include <sys/stat.h>
#include <arpa/inet.h>
#include <sys/types.h>
#include <sys/poll.h>
#include <sys/socket.h>
#include <sys/select.h>
// #include <sys/event.h> // ?????

using std::cout;
using std::cerr;
using std::endl;
using std::string;
using std::vector;
using std::map;
