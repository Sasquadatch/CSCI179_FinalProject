#pragma once
#include<_Common.h>
#include<_ModelLoader.h>

class _FallingObj {
public:
	_FallingObj();
	~_FallingObj();

	vec3 pos;	//position of the object
	vec3 rot;	//current tumbling angles
	vec3 spin;	//tumbling speed

	float radius;	//size of the object, also used for collision
	float velY;	//falling speed
	float maxVel;	//terminal velocity
	float respawnT;	//time left before a destroyed object falls again

	int type = 0;	//which model to draw
	bool isLive = false;

	void spawn(float range, float minY, float maxY, int types);	//random place in the sky
	void update(float deltaT, float groundY, float skyTop, float range, int types);
	void drawObj(_ModelLoader*);
	void drawShadow(GLUquadric*, float groundY);
};
