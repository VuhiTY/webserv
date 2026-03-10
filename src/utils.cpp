#include "include.h"

string getExtension(string file)
{
	unsigned int i = file.size();

	while (i > 0 && file[i] != '.')
		i--;
	
	if (i == 0)
		return ("noext");
	
	string extension;

	while (i < file.size())
	{
		extension += file[i];
		i++;
	}

	return extension;
}

