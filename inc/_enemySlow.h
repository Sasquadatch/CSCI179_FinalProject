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

	// Sprite and hitbox fit (CyberSkull art fills the top 32 of 48 rows, 13 px wide)
	float texV = 32.0f / 48.0f;	//part of the image drawn, cuts the empty rows under the feet
	float hitRad = 0.7f;	//body half width for bullets, matches the visible art
	float hitH = 2.8f;	//body height for bullets
	float wallRad = 0.7f;	//wall collision radius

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