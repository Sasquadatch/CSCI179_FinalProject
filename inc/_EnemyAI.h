#pragma once
#include<_Common.h>

class _Level;

#define maxAIEnemies 64	//room for every enemy of every type in one level
#define maxAIPath 64	//waypoints kept per enemy

//Shared enemy "brain": perception (sight, hearing, memory), path finding, flanking, separation,
//attacker slots. It only decides where to go and whether it may attack; the enemy classes keep
//their own animations, attack clocks and sounds.
class _EnemyAI {
public:
	enum aiState {IDLE, CHASE, INVESTIGATE, SEARCH};

	//---- shared world, filled by _Scene once per frame ----
	static _Level* lvl;
	static vec3 player;	//player eye
	static bool playerLive;
	static float time;	//seconds since start, drives the weave
	static _EnemyAI* list[maxAIEnemies];	//every live enemy this frame
	static int count;
	static bool noisePending;	//a gunshot since the last frame
	static vec3 noisePos;

	static void beginFrame(_Level*, vec3, bool, float);	//level, player eye, player alive, deltaT: clears the list
	static void add(_EnemyAI*, vec3&);	//register a live enemy at its position
	static void endRegister();	//after every add: hear gunshots, hand out attacker slots
	static void makeNoise(vec3);	//gunshot at this point (heard next frame)

	static int maxAttackWeight;	//how many may close in at once (a Mancubus counts 2)
	static int hearCells;	//gunshots carry this many cells of walking distance
	static float shotTrack;	//seconds a gunshot lets enemies track the player
	static float wakeTrack;	//seconds a woken enemy tracks the player

	//---- personality (set once in _Scene::initGL) ----
	float bodyRad = 0.6f;	//for separation
	float wallRad = 0.5f;	//for wall checks
	float flankAmt = 0.5f;	//0..1: how wide it swings around the player
	float sepExtra = 0.8f;	//extra personal space beyond the two bodies
	float memory = 0.75f;	//seconds it keeps tracking the player after losing sight
	float weaveAmt = 0.0f;	//0..1: zig-zag while closing in with sight
	float turnRate = 8.0f;	//radians per second
	float ringDist = 4.5f;	//where it waits when it has no attacker slot
	int slotWeight = 1;
	bool ringStrafe = true;	//circles while waiting (false: holds its ground)
	bool charger = false;	//drops flanking for a straight rush once it has a slot and is close
	bool hitAndRun = false;	//backs off after each swing

	//---- state ----
	int state = IDLE;
	vec3 pos;	//position registered this frame
	vec3 lastKnown;	//where it thinks the player is
	float face = 0;	//facing, radians, atan2(dz, dx)
	float faceGoal = 0;	//idle glance target
	bool sees = false;	//has the player in sight right now
	float seeTimer = 0;	//sight held this long (reaction time before it notices)
	float lostTimer = 0;	//seconds since it lost sight (CHASE)
	float trackTimer = 0;	//> 0: knows where the player is even without sight (woken by a gunshot or a spotter)
	float idleTimer = 0;	//next idle glance
	float searchTimer = 0;	//time left searching
	bool searchGoal = false;	//has a wander point
	vec3 wander;
	bool hasSlot = false;	//may close to melee range
	float backoff = 0;	//> 0: hit and run retreat
	float flankBias = 0;	//this enemy's side and swing (-1..1 times flankAmt)
	float sideDir = 1;	//strafe direction on the ring
	float sideTimer = 0;	//next strafe direction change
	float phase = 0;	//weave phase
	float offX = 0, offZ = 0;	//own spot inside each waypoint cell
	int pathPref = 0;	//tie-break for equally short routes

	//path
	vec3 path[maxAIPath];
	int pathLen = 0, pathIdx = 0;
	float repathTimer = 0;
	int goalC = -1, goalR = -1;	//cell the current path leads to

	//stuck check
	vec3 stuckFrom;
	float stuckTimer = 0;
	float sidestep = 0;	//> 0: stepping sideways to get unstuck
	float stepX = 0, stepZ = 0;
	bool forceRepath = false;

	//---- outputs of think ----
	vec3 move;	//displacement for this frame (x, z)
	float yawDeg = 0;	//model yaw (model faces +X at 0)
	bool moving = false;	//walk animation
	bool wantAttack = false;	//in reach: attack
	bool justSpotted = false;	//noticed the player this frame (sight sound)

	_EnemyAI();
	void reset(vec3);	//new level: idle at this spawn point
	void think(float, vec3&, float, float, bool);	//deltaT, pos, speed, attack distance, frozen (flinching: look, don't move)
	void onHurt();	//shot: knows where the player is
	void onSwingDone();	//one attack finished (hit and run)
	void alertTo(vec3);	//go and look at this point
	void hunt(float);	//seconds: chase the player's real position, even through walls

private:
	void perceive(float);
	void steer(float, float, float);	//deltaT, speed, attack distance
	bool goalDir(vec3, float&, float&, bool&);	//goal -> direction to walk, false if no way there
	void turnTo(float, float);	//angle, deltaT
	void pickWander();
};
