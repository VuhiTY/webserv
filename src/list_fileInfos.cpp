#include "fileInfos.hpp"

fileInfos::fileInfos()
{

}

fileInfos::~fileInfos()
{

}

fileInfos::fileInfos(string p, off_t s, bool d) : path(p), size(s), dir(d)
{

}

fileInfos::fileInfos(const fileInfos& f) : path(f.path), size(f.size), dir(f.dir)
{

}

string	fileInfos::getPath() const
{
	return (path);
}

off_t	fileInfos::getSize() const
{
	return (size);
}

bool	fileInfos::getDih() const
{
	return (dir);
}

void	fileInfos::setPath(string p)
{
	path = p;
}

void	fileInfos::setSize(off_t s)
{
	size = s;
}

void	fileInfos::setDih(bool d)
{
	dir = d;	
}