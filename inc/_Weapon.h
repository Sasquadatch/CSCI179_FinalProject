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
	void initReload(const char* mdl, const char* skin);	//optional reload animation (same placement as the gun)
	void fire();	//start the fire animation and the muzzle flash
	void reset();	//back to idle (new level), cancels a reload
	void raise();	//switched to: comes up from below the screen
	bool busy();	//coming up or reloading: can't shoot yet
	bool canFire();	//rounds in the magazine and not busy
	void refill(int newReserve);	//full magazine and this much reserve
	int addAmmo(int n);	//into the reserve, up to maxAmmo in total, returns how many fit
	bool startReload();	//false if full, already reloading or no reserve
	int updateWeapon(float deltaT);	//reload timer and auto reload, returns a RELOAD_ event
	enum {RELOAD_NONE, RELOAD_STARTED, RELOAD_DONE};
	void drawWeapon(float deltaT, _Camera* cam);	//call last in drawGame, after the world

	_Anim3D gun, flash, reloadMdl;
	_TexLdr gunTex, flashTex, reloadTex;
	bool hasReloadMdl = false;	//no reload model: the gun just dips down and back up

	//firing, set per weapon before initWeapon
	const char* name = "Weapon";
	const char* sound = "sound/shotgun.wav";
	int idleFrame = 0;
	int fireFirst = 1, fireLast = 14;	//frames played once per shot
	float fireDelay = 0.9f;	//seconds per shot, the fire animation is stretched to fit
	int pellets = 1;	//bullets per shot
	float spreadH = 0, spreadV = 0;	//random spread of each bullet, degrees left/right and up/down

	//ammo: one round per shot (not per pellet), magazine refilled from the reserve by reloading
	int magSize = 8;
	int mag = 0, reserve = 0;
	int startReserve = 0;	//reserve given with the weapon when it is picked up
	int maxAmmo = 0;	//most rounds carried, magazine + reserve (0 = no limit)
	bool infiniteReserve = false;	//reloading never runs out (pistol)
	float reloadTime = 1.4f;	//seconds for the whole reload
	bool reloadDip = false;	//reload model's first frame doesn't match idle: dip out and back in to hide the jump
	float dipTime = 0.15f;	//seconds for each half of the dip
	const char* reloadSound = nullptr;	//played when the reload starts
	const char* reloadEndSound = nullptr;	//played when it finishes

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
	bool reloading = false;
	float reloadTimer = 0;	//seconds left in the reload
	bool reloadAnimOn = false;	//reload model is showing (after the dip, if any)
	float flashTip[3] = {0, 0, 0};	//barrel tip, gun file units (set in initWeapon)
	float flashMid[3] = {0, 0, 0};	//centre of the flash model, file units
};
