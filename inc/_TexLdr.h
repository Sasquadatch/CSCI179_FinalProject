#pragma once

#include<_Common.h>

class _TexLdr {
	public:
		_TexLdr();
		~_TexLdr();

		int width, height;	//img Width & Height
		unsigned char* image;	//store img data
		GLuint tex;

		void loadTex(const char*);
		void texBind();

	private:
	protected:

};

