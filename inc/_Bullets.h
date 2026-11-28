#pragma once
#include<_Common.h>

class _Bullets {
public:
	_Bullets();
	~_Bullets();

	bool isLive = false;
	float timer = 0;
	int actionTrigger = 0;

	vec3 dest;	//target
	vec3 src;	//origin
	vec3 pos;

	float t = 0; //increment
	float speed = 0.6;	//fraction of the path covered per second

	enum {IDLE, ACTIVE, HIT};

	void initBlt(vec3);	//fire from the origin towards dest
	void update(vec3 dPos, float deltaT);
	void drawBlt();	//tracer

};
