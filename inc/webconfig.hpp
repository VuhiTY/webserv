#pragma once

#include "include.h"

class ConfigC //Config Class
{
	public :

	enum TYPE{
		MAP, //Map - map (Inception type stuff)
		ARR, //Array - vector
		STR, //String - string
		VAL //Value - int
	};
	ConfigC();
	ConfigC(TYPE);
	ConfigC(const ConfigC&);
	ConfigC& operator=(const ConfigC&);
	~ConfigC();

	ConfigC&	operator[](string);
	ConfigC&	operator[](int);
	bool		operator==(const ConfigC&) const;

	template<typename T>
	T& 						get(); // primary template
	void					setType(TYPE);
	TYPE					getType();
	map<string, ConfigC>&	getMap();
	vector<ConfigC>&		getArr();
	string&					getStr();
	double&					getNum();
	/*TYPE					getType() const;
	map<string, ConfigC>	getMap() const;
	vector<ConfigC>			getArr() const;
	string					getStr() const;
	double					getNum() const;*/
	class ExWrongVal : public std::exception { public :
		const char *what() const throw()
	{ return ("Error: called the wrong type value for ConfigC"); } };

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

		void		up_path(const char *);
		ConfigC		parse(int*); //int is return value
		
		string		is_str(string::iterator& it, string::iterator& end);
		ConfigC		is_val(string::iterator& it, string::iterator& end);
		ConfigC		is_map(string::iterator& it, string::iterator& end);
		ConfigC		is_arr(string::iterator& it, string::iterator& end);

		//exceptions
		class ExAccess : public std::exception { public :
		const char *what() const throw()
		{ return ("Error: file.json was unaccessible"); } };
		class ExBadChar : public std::exception { public :
		const char *what() const throw()
		{ return ("Error: file.json had an unexpected character"); } };
		class ExEmpty : public std::exception { public :
		const char *what() const throw()
		{ return ("Error: file.json had an empty input"); } };
};
