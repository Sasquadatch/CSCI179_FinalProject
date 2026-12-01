#include<_Common.h>

#pragma once

class _LoadShdr {
public:
	_LoadShdr();
	~_LoadShdr();

	void loadFile(const char*, string&);	//read and load shader
	unsigned vs, fs, prog;
	unsigned int loadShdr(string&, unsigned int);
	void initShdr(const char*, const char*);	//vertex shader and fragment shader
	void cleanUp();
};

