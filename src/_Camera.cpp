#include "_Camera.h"

_Camera::_Camera() {};
_Camera::~_Camera() {};

void _Camera::camInit() {
	eye.x = 0; eye.y = eyeHeight; eye.z = 10;	//eyes of the player
	up.x = 0; up.y = 1; up.z = 0;
	step = walkSpeed;
	isSprinting = false;
	jumpH = jumpVel = 0;
	onGround = true;
	bobPhase = bobAmount = bobOffset = 0;
	velX = velZ = 0;	//no leftover slide after a reset
	rot.x = 0;
	rot.y = 0;
	rot.z = 0;

	distance = 10;
	rotateXY();
}

void _Camera::camReset() {
	camInit();
}

void _Camera::rotateXY() {
	//first person: the eye is the player, the viewing point is in front of it
	if (rot.y > 89.0) rot.y = 89.0;
	if (rot.y < -89.0) rot.y = -89.0;

	des.x = eye.x + distance * cos(rot.y * PI / 180.0) * sin(rot.x * PI / 180.0);
	des.y = eye.y + distance * sin(rot.y * PI / 180.0);
	des.z = eye.z - distance * cos(rot.y * PI / 180.0) * cos(rot.x * PI / 180.0);
}

void _Camera::rotateUD() {

}

void _Camera::MvFdBd(float dir) {
	//along the facing direction
	eye.x += dir * step * sin(rot.x * PI / 180.0);
	eye.z -= dir * step * cos(rot.x * PI / 180.0);
	rotateXY();
}

void _Camera::MvLtRt(float dir) {
	//across the facing direction
	eye.x += dir * step * cos(rot.x * PI / 180.0);
	eye.z += dir * step * sin(rot.x * PI / 180.0);
	rotateXY();
}

void _Camera::slide(float deltaT, float fwd, float side) {
	//target velocity from the keys: forward = (sin, -cos), right = (cos, sin)
	float s = sin(rot.x * PI / 180.0);
	float c = cos(rot.x * PI / 180.0);
	float tx = (fwd * s + side * c) * step;
	float tz = (-fwd * c + side * s) * step;
	bool input = (fwd != 0 || side != 0);

	//ease toward the target, frame rate independent (Doom friction is per 1/35 s tic)
	float k = pow(input ? accelFric : stopFric, 35.0f * deltaT);
	velX = tx + (velX - tx) * k;
	velZ = tz + (velZ - tz) * k;

	if (!input && velX * velX + velZ * velZ < 0.05 * 0.05) velX = velZ = 0;	//come to rest

	eye.x += velX * deltaT;
	eye.z += velZ * deltaT;
	rotateXY();
}

void _Camera::jump() {
	if (!onGround) return;	//prevent double jump
	jumpVel = jumpPower;
	onGround = false;
}

void _Camera::updateHeight(float deltaT, bool moving) {
	//jump
	if (!onGround) {
		jumpVel -= GRAVITY * deltaT;
		jumpH += jumpVel * deltaT;
		if (jumpH <= 0) {
			jumpH = 0;
			jumpVel = 0;
			onGround = true;
		}
	}

	//head bob
	float target = (moving && onGround) ? 1.0f : 0.0f;
	float ease = 8.0f * deltaT;
	if (ease > 1.0f) ease = 1.0f;
	bobAmount += (target - bobAmount) * ease;

	if (moving && onGround) bobPhase += deltaT * (isSprinting ? bobRateSprint : bobRate);
	float amp = isSprinting ? bobSprint : bobWalk;
	bobOffset = bobAmount * amp * sin(bobPhase);

	eye.y = eyeHeight + jumpH + bobOffset;
	rotateXY();
}

void _Camera::SetupCam() {
	gluLookAt(eye.x, eye.y, eye.z,
		des.x, des.y, des.z,
		up.x, up.y, up.z);
}
