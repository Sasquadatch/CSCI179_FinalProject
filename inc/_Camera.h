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

	void camInit();
	void camReset();

	void rotateXY();
	void rotateUD();
	void MvFdBd(float dir);
	void MvLtRt(float dir);
	void jump();
	void updateHeight(float deltaT, bool moving);	//jump, gravity and head bob

	void SetupCam();

protected:

private:



};
