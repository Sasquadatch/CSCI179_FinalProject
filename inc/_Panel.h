#pragma once
#include<_Common.h>
#include<_TexLdr.h>

class _Panel {
public:
	_Panel();
	~_Panel();

	vec3 pos;	//center of the panel
	vec3 scl;	//half width / half height

	_TexLdr* myTex = new _TexLdr();

	void initPanel(const char*);	//image file
	void drawPanel();
	bool contains(float, float) const;	//is the point inside the panel
};
