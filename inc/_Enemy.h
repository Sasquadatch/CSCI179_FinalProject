#pragma once
#include<_Common.h>
#include<_Anim3D.h>
#include<_TexLdr.h>

#define numberOfEnemyActions 6

class _Enemy {
public:
	_Enemy();
	~_Enemy();

	void initEnms(const char*, const char*, const char*);	//mdl path, skin path, actiontrigger
	void update(float, vec3&, vec3&, float);	//timer, pos, player pos
	void drawEnms(float);	//timer

	//3D model (Pinky Demon)
	void initModel(const char* mdl, const char* skin, const char* dieMdl, const char* dieSkin);
	void setState(int s);	//change state and restart its animation
	void kill();	//start the death animation
	bool takeHit(int dmg);	//lose dmg health: flinch, or die (returns true) at 0
	bool inPain = false;	//flinching: stands still until the pain animation has played forward and back
	int health = 20;	//2 pistol bullets
	int maxHealth = 20;
	bool use3D = false;	//true after initModel: draw the model instead of the sprite
	bool dying = false;	//dead but still drawn (death animation, then the corpse)
	float yaw = 0;	//degrees about Y, the model faces +X at 0

	//sounds: the enemy asks, _Scene plays them (volume by distance)
	const char* takeSound(bool& idle);	//sound asked for (or nullptr), cleared once taken; idle = true for a growl
	void resetSounds();	//new level: fresh random idle timer, no attack in progress
	void updateSounds(float, bool);	//timer, close enough to bite: count down and ask for growls / bite sounds
	const char* sndOut = nullptr;
	bool sndIdle = false;
	float idleSndTimer = 0;	//counts down to the next growl while it isn't biting
	float attackSndTimer = 0;	//counts down to the next bite sound while it keeps biting
	bool wasAttacking = false;	//biting last update: a new bite starts with a sound
	int lastIdleSnd = -1, lastAtkSnd = -1;	//last picks, so the same one doesn't repeat twice in a row


	_Anim3D Enms[numberOfEnemyActions];
	_TexLdr myTex[numberOfEnemyActions];

	enum enemyState {IDLE, RUNL, RUNR, ATTACK, DIE, PAIN};

	vec3 pos;	//enemy pos
	vec3 siz;	//size of enemy
	float bodyRad = 0.6f;	//body radius on the ground, keeps enemies and the player apart
	bool active = false;	//aware state
	int actionTrigger = IDLE;

	// Sprite Animation
	int currentFrame = 0;
	float animTimer = 0.0f;
	float animSpeed = 0.2f;

	// Enemy movement
	float moveSpeed = 5.0f;

	// Enemy respawn
	float respawnTimer = 0.0f;
};

