#pragma once

#include <exception>
#include <iostream>
#include <unistd.h>
#include <fstream>
#include <ostream>
#include <sstream>
#include <fcntl.h>
#include <vector>
#include <string>
#include <cmath> 
#include <map>

//using std::exception;
using std::vector;
using std::string;
using std::cout;
using std::cerr;
using std::endl;
using std::map;

class ConfigC//Config Class
{
	public :

	enum TYPE{
		MAP,//Map - map (Inception type stuff)
		ARR,//Array - vector
		STR,//String - string
		VAL//Value - int
	};
	ConfigC();
	ConfigC(TYPE);
	ConfigC(const ConfigC&);
	ConfigC& operator==(const ConfigC&);
	~ConfigC();

	ConfigC&	operator[](string);
	ConfigC&	operator[](int);

	void					setType(TYPE);
	TYPE					getType();
	map<string, ConfigC>&	getMap();
	vector<ConfigC>&		getArr();
	string&					getStr();
	double&					getNum();

	private :

	TYPE					type;
	map<string, ConfigC>	m;
	vector<ConfigC>			a;
	string					s;
	double					v;
};

class	webconfig
{
	private :

		string	def_path;

	public	:

		//default path vs defined path
		webconfig();
		webconfig(char *);
		~webconfig();

		void		up_path(char *);
		ConfigC		parse(int&);//int is return value
		
		string		is_str(string::iterator& it, string::iterator& end);
		ConfigC		is_val(string::iterator& it, string::iterator& end);
		ConfigC		is_map(string::iterator& it, string::iterator& end);
		ConfigC		is_arr(string::iterator& it, string::iterator& end);

		//exceptions
		class ExAccess : public std::exception { public :
		const char *what() const throw()
		{ return ("Error: file was unaccessible"); } };
		class ExBadChar : public std::exception { public :
		const char *what() const throw()
		{ return ("Error: config file had an unexpected character"); } };
};
