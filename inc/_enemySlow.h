#pragma once
#include <_Common.h>
#include <_TexLdr.h>
#include <_Anim3D.h>
#include <_EnemyAI.h>
#include <string>

class _enemySlow
{
	public:
	_enemySlow();
	~_enemySlow();

	void initEnms(const char*, const char*);	//mdl path, skin path, actiontrigger
	void update(float, vec3&, vec3&, float);	//timer, pos, player pos
	void drawEnms(float);	//timer

	void takeHit(int dmg);	//lose dmg health, die at 0

	//3D model (Mancubus)
	void initModel(const char* dir);	//folder with the Mancubus files, e.g. "mdl/Mancubus/"
	void resetModel();	//alive again (new level)
	_Anim3D body;	//Manc.md2: walk 0-5, attack 6-8, pain 9
	_Anim3D die1, die1Guns;	//death part 1: Mancdeath_2 (+ arm cannons), frames 4-7
	_Anim3D die2, die2Guns;	//death part 2: Mancdeath_4 frames 0-6 (+ arm cannons, 1 frame)
	_TexLdr skin, fireSkin, fireSkin2, die1Skin, die2Skin;
	bool use3D = false;	//true after initModel: draw the model instead of the sprite
	bool dying = false;	//dead but still drawn (death animation, then the corpse)
	int deathPart = 0;	//1 or 2 while dying
	bool attacking = false;	//close to the player: attack frames
	float attackTime = 0;	//seconds into the attack loop, picks the glowing skin
	float atkFps = 6.0f;	//attack animation speed (frames 6-8)
	int atkFrames = 3;	//frames in one attack
	int atkHitFrame = 1;	//frame the attack lands on (frame 7: the cannons fire)
	float atkRest = 0.5f;	//seconds holding the wind-up pose between attacks (attack + rest = 1 s)
	float attackRange = 2.0f;	//walks up to this distance, then attacks (bodies touch at 1.5: bodyRad + player radius)
	float attackSlack = 0.5f;	//keeps attacking, and still hits, until the player is this much further away
	bool landedHit = false;	//true for the one update an attack lands (_Scene applies the damage)
	bool wasPain = false;	//pain pose showing last frame: blend in and out of it
	float painTimer = 0;	//> 0: pain frame after a hit
	float yaw = 0;	//degrees about Y, the model faces +X at 0
	float mdlHeight = 3.0f;	//world units, about the old sprite

	//sounds: the enemy asks, _Scene plays them (volume by distance)
	const char* takeSound(bool& idle);	//sound asked for (or nullptr), cleared once taken; idle = true for a groan
	void resetSounds();	//new level: fresh random idle timer, no attack in progress
	void updateSounds(float, bool);	//timer, attacking: count down and ask for groans / roars
	const char* sndOut = nullptr;
	bool sndIdle = false;
	float idleSndTimer = 0;	//counts down to the next groan while it isn't attacking
	int lastIdleSnd = -1, lastAtkSnd = -1;	//last picks, so the same one doesn't repeat twice in a row

	_TexLdr myTex[2];

	enum enemyState { IDLE, RUNL, RUNR,};

	_EnemyAI ai;	//perception, path finding and positioning (where to go, when it may attack)
	bool moving = false;	//walking this frame (walk vs stand animation)

	vec3 pos;	//enemy pos
	vec3 siz;	//size of enemy

	// Sprite and hitbox fit (CyberSkull art fills the top 32 of 48 rows, 13 px wide)
	float texV = 32.0f / 48.0f;	//part of the image drawn, cuts the empty rows under the feet
	float hitRad = 1.1f;	//body half width for bullets, matches the visible art
	float hitH = 2.9f;	//body height for bullets
	float wallRad = 1.0f;	//wall collision radius
	float bodyRad = 1.0f;	//body radius on the ground, keeps enemies and the player apart

	bool active = false;	//aware state
	int actionTrigger = IDLE;

	// Sprite Animation
	int currentFrame = 0;
	float animTimer = 0.0f;
	float animSpeed = 0.3f;

	// Enemy movement
	float moveSpeed = 1.5f;

	// Health
	int health = 100;	//3 pistol bullets
	int maxHealth = 100;

	// Enemy respawn
	float respawnTimer = 0.0f;

};