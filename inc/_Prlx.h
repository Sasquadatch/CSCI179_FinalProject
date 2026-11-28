#pragma once
#include<_Common.h>
#include<_TexLdr.h>

class _Prlx {
	public:
		_Prlx();
		~_Prlx();

		_TexLdr* bckTex = new _TexLdr;

		void drwBkgnd(float, float);	//draw background: width/height
		void initPrlx(const char*);	//init Paralax: filename
		void scrlPrlx(bool Auto, string, float, float);	//scroll paralax: direction/speed/time

		float xMin, xMax, yMin, yMax;
		float speed = 0.005;
		float timer = 0;
};

