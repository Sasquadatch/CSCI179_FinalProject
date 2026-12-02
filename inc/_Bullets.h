#pragma once
#include<_Common.h>

class _Bullets {
public:
	_Bullets();
	~_Bullets();

	bool isLive = false;
	int actionTrigger = 0;
	float life = 0;	//seconds since fired
	float maxLife = 2.0;	//range = speed * maxLife = 80 units, raise for bigger maps
	float speed = 40.0;	//units per second
	float radius = 0.2;
	float tail = 1.5;	//tracer length

	vec3 pos;
	vec3 dir;	//unit direction
	col4 headCol;	//tracer colors
	col4 tailCol;

	enum {IDLE, ACTIVE, HIT};

	void fire(vec3, vec3);	//origin, direction
	void update(float);	//deltaT
	void drawBlt();	//tracer
};
