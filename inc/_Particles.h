#pragma once

#include<_Common.h>
#include<_Quad.h>
#include<_LoadShdr.h>

class _Particles : public _Quad
{
public:
	_Particles();
	~_Particles();

	int numDrops = 0;
	int newDrops = 0;

	float timer;

	typedef struct
	{
		bool isLive;  // check is it live
		vec3 pos;     // position of the movement
		vec3 scale;   // set size
		vec3 dir;     // direction of the movement
		col4 color;   // color of the particle
		vec3 vel;     // velocity
		float alpha;  // to fading color for life time
		float mass;   // mass for physics
		float inRad; // inner radius of movement
		float outRad; //outer radius
		float theta;  // angle of direction
		float t;      // for parametic movements
	} prts;

	prts drops[MAX_PARTICLES];
	void drawParticles();
	void lifeTime(float);
	void genParticles(vec3);
	void initParticles(const char*);
	void drawQuads(vec3);

	_LoadShdr* shd = new _LoadShdr();
};

