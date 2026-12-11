#pragma once
#include<_Common.h>
#include<_Anim3D.h>
#include<_TexLdr.h>
#include<_EnemyAI.h>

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
	int lastIdleSnd = -1, lastAtkSnd = -1;	//last picks, so the same one doesn't repeat twice in a row

	//bite: damage lands once per bite animation, on the frame the jaws close
	float attackRange = 1.5f;	//walks up to this distance, then bites (bodies touch at 1.1: bodyRad + player radius)
	float attackSlack = 0.5f;	//keeps biting, and still hits, until the player is this much further away
	float biteFps = 10.0f;	//bite animation speed (frames 14-18)
	int biteFrames = 5;	//frames in one bite
	int biteHitFrame = 2;	//frame the bite lands on (Doom's demon bites on its 3rd attack frame)
	float biteRest = 0.5f;	//seconds standing idle between bites (bite + rest = 1 s per attack)
	float biteClock = 0;	//seconds into the current bite + rest, kept in step with the ATTACK animation
	bool wasBiting = false;	//biting last update: a new bite starts the clock over
	bool landedHit = false;	//true for the one update a bite lands (_Scene applies the damage)


	_Anim3D Enms[numberOfEnemyActions];
	_TexLdr myTex[numberOfEnemyActions];

	enum enemyState {IDLE, RUNL, RUNR, ATTACK, DIE, PAIN};

	_EnemyAI ai;	//perception, path finding and positioning (where to go, when it may bite)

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

