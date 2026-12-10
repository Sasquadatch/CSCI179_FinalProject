#pragma once
#include<_Common.h>
#include<_Anim3D.h>
#include<_TexLdr.h>
#include<_Camera.h>

//One first person weapon (Doom style): an MD2 view model drawn fixed to the camera, on top of the world,
//plus how it fires (delay, pellets, spread, sound). _Scene keeps one _Weapon per weapon type.
//The mod's view models have their origin at the eye and face +X, so they only need a turn and a scale.
class _Weapon
{
public:
	_Weapon();
	~_Weapon();

	void initWeapon(const char* gunMdl, const char* gunSkin, const char* flashMdl, const char* flashSkin);
	void fire();	//start the fire animation and the muzzle flash
	void reset();	//back to idle (new level)
	void raise();	//switched to: comes up from below the screen
	bool busy();	//still firing or coming up: can't shoot yet
	void drawWeapon(float deltaT, _Camera* cam);	//call last in drawGame, after the world

	_Anim3D gun, flash;
	_TexLdr gunTex, flashTex;

	//firing, set per weapon before initWeapon
	const char* name = "Weapon";
	const char* sound = "sound/shotgun.wav";
	int idleFrame = 0;
	int fireFirst = 1, fireLast = 14;	//frames played once per shot
	float fireDelay = 0.9f;	//seconds per shot, the fire animation is stretched to fit
	int pellets = 1;	//bullets per shot
	float spreadH = 0, spreadV = 0;	//random spread of each bullet, degrees left/right and up/down

	//placement, picked with preview renders of the game's camera (45 degree fov, near plane 0.3)
	float viewScale = 0.03f;	//file units -> eye space units
	vec3 offset;	//eye space position of the model origin (the mod's eye point)
	bool mirror = true;	//the mod mirrors its view models: puts the gun on the right
	float flashScale = 1.0f;	//size of the muzzle flash

	float bobX = 0.04f, bobY = 0.03f;	//weapon sway while walking, scaled by the camera's bob
	float flashTime = 0.1f;	//seconds the flash stays visible
	float raiseTime = 0.25f;	//seconds to come up after switching
	float raiseDrop = 0.3f;	//how far below its spot it starts

	bool firing = false;
	float flashTimer = 0;
	float raiseTimer = 0;
	float flashTip[3] = {0, 0, 0};	//barrel tip, gun file units (set in initWeapon)
	float flashMid[3] = {0, 0, 0};	//centre of the flash model, file units
};
