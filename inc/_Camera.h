#pragma once
#include <_Common.h>

class _Camera {
public:

	_Camera();
	~_Camera();

	vec3 eye; // camemra location (eyes of the player)
	vec3 des; // where you looking at
	vec3 up; // head orientation

	float step; // movement speed (units per second)
	vec3 rot; //rotate camera (x: left/right, y: up/down)
	float distance; // distance from camera to the viewing point

	float walkSpeed = 8.0;	//units per second
	float sprintMult = 1.8;	//speed multiplier while sprinting
	bool isSprinting = false;

	float eyeHeight = 2.0;	//eyes above the floor
	float jumpH = 0;	//height above the floor while in the air
	float jumpVel = 0;	//vertical speed of the jump
	float jumpPower = 6.0;	//take off speed, about 1.8 units high
	bool onGround = true;

	float bobPhase = 0;	//head bob cycle
	float bobAmount = 0;	//0 standing still, 1 walking: eases in and out
	float bobOffset = 0;	//current head offset
	float bobWalk = 0.18;	//bob height walking (Doom style: strong, about a tenth of eye height)
	float bobSprint = 0.28;	//bob height sprinting
	float bobRate = 11.0;	//cycle speed walking, about 0.57 s per bob like Doom
	float bobRateSprint = 14.0;	//cycle speed sprinting

	float velX = 0, velZ = 0;	//horizontal momentum, units per second
	float accelFric = 0.70;	//per-tic carry-over while keys are held (lower = snappier start)
	float stopFric = 0.90625;	//per-tic carry-over after release, Doom's FRICTION (0xE800/0x10000)

	void camInit();
	void camReset();

	void rotateXY();
	void rotateUD();
	void MvFdBd(float dir);
	void MvLtRt(float dir);
	void slide(float deltaT, float fwd, float side);	//keys -> velocity -> eye, Doom style glide
	void jump();
	void updateHeight(float deltaT, bool moving);	//jump, gravity and head bob

	void SetupCam();

protected:

private:



};
