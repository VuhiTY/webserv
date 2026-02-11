#pragma once

#include "include.h"

class Request
{
	private:
		string _method;
		string _path;
		string _HTTPVersion;
		map<string, string> _headers;

	public:
		// getters
		string getMethod();
		string getPath();
		string getHTTPVersion();
		map<string, string> getHeaders();

		// setters
		// please dont use these 
		void setMethod(string method);
		void setPath(string path);
		void setHTTPVersion(string version);
		void addHeader(string header);

		// member functions
		int printRequest();
};
