#pragma once

#include "include.h"

class fileInfos
{
	private:

	string	path;
	off_t	size;
	bool	dir;

	public:

	fileInfos();
	~fileInfos();
	fileInfos(string, off_t, bool);
	fileInfos(const fileInfos&);

	string	getPath() const;
	off_t	getSize() const;
	bool	getDih() const;
	void	setPath(string);
	void	setSize(off_t);
	void	setDih(bool);
	
};