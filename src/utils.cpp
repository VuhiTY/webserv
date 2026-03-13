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

string percentDecoder(string str)
{
	size_t pos;

	// checking if str contains '+' to replace with ' '
	while (1)
	{
		pos = str.find('+');
		if (pos == str.npos)
			break;
		
		str[pos] = ' ';
	}

	// checking for any %xx to replace with the correponding char
	int code;
	int count = 1;
	while (1)
	{
		std::stringstream convert; // variables are here so they reset with each iteration
		string repl;

		size_t adj = 0;
		for (int i = 0; i < count; i++) // adjusting for actual '%' (hexcode 25)
		{
			pos = str.find('%', adj);
			if (pos == str.npos)
				break;
			adj = pos + 1;
		}
		if (pos == str.npos)
			break;

		convert << str[pos + 1] << str[pos + 2];
		convert >> std::hex >> code;

		repl += static_cast<char>(code);
		str.replace(pos, 3, repl);
		if (code == 37)
			count++;
	}

	return str;
}
