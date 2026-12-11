#pragma once
#include<_Common.h>

class _Bullets {
public:
	_Bullets();
	~_Bullets();

	bool isLive = false;
	int actionTrigger = 0;
	float life = 0;	//seconds since fired
	float maxLife = 1.0;	//range = speed * maxLife = 100 units, raise for bigger maps
	float speed = 100.0;	//units per second, _Scene substeps the move so it can't skip walls
	float radius = 0.2;
	int damage = 10;	//health taken from an enemy on a hit (set by the weapon that fired it)
	float tail = 3.0;	//tracer length

	vec3 pos;
	vec3 dir;	//unit direction
	vec3 visOff;	//tracer drawn shifted by this at the start (toward the gun's muzzle), hits still use pos
	float blendDist = 32.0;	//units of flight until the tracer is back on the real path
	col4 headCol;	//tracer colors
	col4 tailCol;

	enum {IDLE, ACTIVE, HIT};

	void fire(vec3, vec3);	//origin, direction
	void update(float);	//deltaT
	void drawBlt();	//tracer
};
