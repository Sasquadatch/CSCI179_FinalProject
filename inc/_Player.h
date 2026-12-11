#pragma once
#include<_Common.h>
#include<_TexLdr.h>
#include<_Anim3D.h>

class _Player
{
public:
	_Player();
	~_Player();

	void initPlayer(const char* filaName, const char* skin, int trigger);
	void initPlayer(const _Anim3D& source, int trigger);	//reuse an already-loaded model
	void drawPalyer(float);
	int ActionTrigger = 0;

	_Anim3D myPlayer[5];
	_TexLdr myTex[5];

	enum {STAND,ELBOW,WALK,JUMP,CLIMB};

	vec3 pos;
	vec3 scale;
	bool isLive = true;

	float radius = 0.5;	//wall collision
	int health = 100;
	float fireTimer = 0;	//time until next shot allowed
	float hurtTimer = 0;	//red flash in the HUD

	//death animation: the view falls to the floor and tips over, then the screen fades out
	float deathTimer = 0;	//seconds since health hit 0
	float deathStartY = 0;	//eye height when the player died (could be mid jump)
	float deathFall = 0.8f;	//seconds to hit the floor
	float deathTime = 2.2f;	//seconds until the game over screen
	float deathEyeY = 0.4f;	//eye height lying on the floor
	float deathRoll = 30.0f;	//degrees the view tips sideways

	void hurt(int);	//damage
};

