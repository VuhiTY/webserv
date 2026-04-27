#include "../inc/webserv.hpp"

void	webserv::config_override(ConfigC& base, ConfigC& add)
{
	map<string, ConfigC>	add_map;
	switch (add.getType())
	{
		case ConfigC::MAP:
			base.setType(ConfigC::MAP);
			add_map = add.getMap();
			for (map<string, ConfigC>::iterator it = add_map.begin(); it != add_map.end(); it++)
				config_override(base[it->first], add_map[it->first]);
			return ;
		case ConfigC::ARR:
			base.setType(ConfigC::ARR);
			base.getArr() = add.getArr();
			return ;
		case ConfigC::STR:
			base.setType(ConfigC::STR);
			base.getStr() = add.getStr();
			return ;
		case ConfigC::VAL:
			base.setType(ConfigC::VAL);
			base.getNum() = add.getNum();
			return ;
	}
}

void	webserv::check_default_local(ConfigC& ld)
{
	ld.get<map<string, ConfigC> >().at("Cgi").get<double>();
	ld.get<map<string, ConfigC> >().at("Cgi-Path").get<string>();
	ld.get<map<string, ConfigC> >().at("ClientMaxBodySize").get<double>();
	ld.get<map<string, ConfigC> >().at("Listing").get<double>();
	ld.get<map<string, ConfigC> >().at("Upload").get<double>();
	ld.get<map<string, ConfigC> >().at("Method").get<vector<ConfigC> >();
}

void	webserv::check_default(ConfigC& dc)
{
	map<string, ConfigC>& d = dc.get<map<string, ConfigC> >();
		d.at("PageIsDirectory").get<string>();
		d.at("PageNotFound").get<string>();
		d.at("Database").get<string>();
		d.at("Home").get<string>();
		d.at("Save").get<string>();
		map<string, ConfigC> l = d.at("Location").get<map<string, ConfigC> >();
			l.at("default").get<map<string, ConfigC> >();
			check_default_local(l["default"]);
		d["Location"].getMap() = l;
}

//"0.0.0.0", 54000 => default values to put in config
//Ipa is useless, port is used and should be reusable, need to save every res and all their binded s
webserv::webserv(ConfigC config) : c(config)
{
	pollfd stdin_fd;
	stdin_fd.fd = 0; // STDIN_FILENO
	stdin_fd.events = POLLIN;
	stdin_fd.revents = 0;
	m.push_back(stdin_fd);

	webconfig html;
	html.up_path("Data/sys/html_codes.json");
	int e = 0;
	_dir = "./";
	codes = html.parse(&e);
	map<string, ConfigC> ugly = c.get<map<string, ConfigC> >();
	check_default(ugly.at("default"));
	vector<ConfigC> cp = c.getMap().at("port").get<vector<ConfigC> >();
	for (vector<ConfigC>::iterator it = cp.begin(); it != cp.end(); it++)
	{
		ConfigC fport = c["default"];
		if (c.getMap().find((*it).get<string>()) != c.getMap().end())
			config_override(fport, c[(*it).get<string>()]);
		check_default(fport);
		c[(*it).get<string>()] = fport;
	}
	for (vector<ConfigC>::iterator it = cp.begin(); it != cp.end(); it++)
	{
		if (!init((*it).get<string>()))
			cout << (*it).getStr() << " initialised successfully" << endl;
	} //missing default/special config
	if (pl.empty())
		throw ExInvalidConfig();
	// c.toJson("test.json");
}

int	webserv::init(string p)//implement multiple ports pls
{
	if (p.empty())
		return (cerr << "invalid port" << endl, 1);
	//s = socket(AF_INET, SOCK_STREAM | SOCK_NONBLOCK, 0); //linux only
	int s = socket(AF_INET, SOCK_STREAM, 0);
	if (s < 0)
		return (cerr << "socket() failed in init" << endl, 1);
	int on = 1; //on or off
	if (0 > setsockopt(s, SOL_SOCKET,  SO_REUSEADDR, (char *)&on, sizeof(on)))
		return (close(s), cerr << "reusable sockets failed in init" << endl, 1);

	hints.ai_flags		= AI_PASSIVE;
	hints.ai_protocol	= 0;
	hints.ai_addrlen	= 0;
	hints.ai_addr		= NULL;
	hints.ai_canonname	= NULL;
	hints.ai_next		= NULL;
	hints.ai_family		= AF_INET; //check if settings are correct
	hints.ai_socktype = SOCK_STREAM;

	//res[p] gets created on the spot
	res[p] = NULL;
	if (0 > getaddrinfo("127.0.0.1", p.c_str(), &hints, &(res[p]))) //dont forget to freeaddr//NULL can be replaced by "localhost"
		return (close(s), cerr << "getaddrinfo() failed in init" << endl, 1);
	if (0 > bind(s, res[p]->ai_addr, res[p]->ai_addrlen))
		return (close(s), freeaddrinfo(res[p]), cerr << "bind() failed in init" << endl, 1);
	if (0 > listen(s, SOMAXCONN))
		return (close(s), freeaddrinfo(res[p]), cerr << "listen() failed in init" << endl, 1);
	fcntl(s, F_SETFL, fcntl(s, F_GETFL) | O_NONBLOCK); //for mac

	sl.push_back(s);
	pl.push_back(p);
	pollfd add;
	add.fd = s;
	add.events = POLLIN;
	add.revents = 0;
	m.push_back(add); //push_back the full pollfd struct
	return (0);
}

webserv::~webserv()
{
	for (size_t l = 0; l < _usr.size(); l++)
		_usr[l].save();
	for (size_t k = 0; k < m.size(); k++)
	{
		if (m[k].fd > 0)
			close(m[k].fd); // >:D 
	}
	for (map<string, addrinfo *>::iterator it = res.begin(); it != res.end(); it++)
	{
		if (it->second)
			freeaddrinfo(it->second);
	}
	for (vector<Request>::iterator it = _req.begin(); it != _req.end(); it++)
		it->killtmp();
}
