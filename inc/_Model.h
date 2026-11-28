#pragma once

#include <_Common.h>
#include<_TexLdr.h>

class _Model	{
	public:
		_Model();
		~_Model();

		vec3 pos;	//position of the model
		vec3 rot;	//rotation of the model
		vec3 scl;	//scale of model
		col4 col;	//color of model

		_TexLdr *myTex = new _TexLdr();
		void initModel(const char*);

		void drawModel();

};

