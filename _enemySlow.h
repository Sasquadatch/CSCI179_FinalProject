#pragma once
#include <_Common.h>
#include <_TexLdr.h>

class _enemySlow
{
	public:
	_enemySlow();
	~_enemySlow();

	void initEnms(const char*, const char*);	//mdl path, skin path, actiontrigger
	void update(float, vec3&, vec3&, float);	//timer, pos, player pos
	void drawEnms(float);	//timer

	void takeHit();

	_TexLdr myTex[2];

	enum enemyState { IDLE, RUNL, RUNR,};

	vec3 pos;	//enemy pos
	vec3 siz;	//size of enemy

	bool active = false;	//aware state
	int actionTrigger = IDLE;

	// Sprite Animation
	int currentFrame = 0;
	float animTimer = 0.0f;
	float animSpeed = 0.3f;

	// Enemy movement
	float moveSpeed = 1.5f;

	// Health
	int health = 3;
	int maxHealth = 3;

	// Enemy respawn
	float respawnTimer = 0.0f;

};