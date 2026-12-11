#pragma once
#include<_Common.h>
#include<_Anim3D.h>
#include<_TexLdr.h>
#include<_Camera.h>
#include<_Bullets.h>
#include<string>

//One first person weapon (Doom style): an MD2 view model drawn fixed to the camera, on top of the world,
//plus how it fires (delay, pellets, spread, sound). _Scene keeps one _Weapon per weapon type.
//The mod's view models have their origin at the eye and face +X, so they only need a turn and a scale.
class _Weapon
{
public:
	_Weapon();
	~_Weapon();

	void setupPistol();	//stats and model paths of each weapon, call before loadModels
	void setupShotgun();
	void loadModels();	//initWeapon and initReload with the paths set by the setup
	void initWeapon(const char* gunMdl, const char* gunSkin, const char* flashMdl, const char* flashSkin);
	void initReload(const char* mdl, const char* skin);	//optional reload animation (same placement as the gun)
	int shoot(_Camera* cam, _Bullets* blts, int count);	//fire pellets into free bullets, uses a round, returns how many went out
	const char* takeSound();	//sound the weapon asked for (or nullptr), cleared once taken
	void giveLoaded();	//picked up: full magazine plus startReserve
	void clearAmmo();	//no rounds at all (new game)
	std::string hudText();	//"name mag / reserve" for the window title
	void fire();	//start the fire animation and the muzzle flash
	void reset();	//back to idle (new level), cancels a reload
	void raise();	//switched to: comes up from below the screen
	bool busy();	//coming up or reloading: can't shoot yet
	bool canFire();	//rounds in the magazine and not busy
	void refill(int newReserve);	//full magazine and this much reserve
	int addAmmo(int n);	//into the reserve, up to maxAmmo in total, returns how many fit
	bool startReload();	//false if full, already reloading or no reserve
	void stopReload();	//one shell at a time: stop after the shell going in now
	bool updateWeapon(float deltaT);	//reload and auto reload, true when the ammo shown changed
	enum {RL_NONE, RL_DIP_OUT, RL_LOAD, RL_EXIT};	//reload phases
	void beginLoad();	//reload model in view: first shell, or the whole magazine reload
	void drawWeapon(float deltaT, _Camera* cam);	//call last in drawGame, after the world
	void muzzleEye(float out[3]);	//barrel tip in eye space (x right, y up, -z forward), for the tracers

	_Anim3D gun, flash, reloadMdl;
	_TexLdr gunTex, flashTex, reloadTex;
	bool hasReloadMdl = false;	//no reload model: the gun just dips down and back up

	//model files, set by the setup functions
	const char* gunMdl = nullptr;
	const char* gunSkin = nullptr;
	const char* flashMdl = nullptr;
	const char* flashSkin = nullptr;
	const char* reloadMdlPath = nullptr;	//nullptr: no reload model
	const char* reloadSkin = nullptr;

	//firing, set per weapon before initWeapon
	const char* name = "Weapon";
	const char* sound = "sound/shotgun.wav";
	int idleFrame = 0;
	int fireFirst = 1, fireLast = 14;	//frames played once per shot
	float fireDelay = 0.9f;	//seconds per shot, the fire animation is stretched to fit
	int pellets = 1;	//bullets per shot
	int damage = 10;	//per bullet (per pellet for the shotgun); demon has 20 health, brute 30
	float spreadH = 0, spreadV = 0;	//random spread of each bullet, degrees left/right and up/down

	//ammo: one round per shot (not per pellet), magazine refilled from the reserve by reloading
	int magSize = 8;
	int mag = 0, reserve = 0;
	int startReserve = 0;	//reserve given with the weapon when it is picked up
	int maxAmmo = 0;	//most rounds carried, magazine + reserve (0 = no limit)
	bool infiniteReserve = false;	//reloading never runs out (pistol)
	float reloadTime = 1.4f;	//magazine reload: seconds for the whole reload
	bool reloadDip = false;	//reload model's first frame doesn't match idle: dip out and back in to hide the jump
	float dipTime = 0.2f;	//seconds for each half of the dip
	const char* reloadSound = nullptr;	//magazine: when the reload starts; one shell at a time: each shell
	const char* reloadEndSound = nullptr;	//magazine: when it finishes; one shell at a time: the closing pump

	//one shell at a time (shotgun): loop the load frames once per shell, then play the exit frames
	bool perShell = false;
	int loadFirst = 0, loadLast = 0;	//reload model frames for one shell
	int exitFirst = 0, exitLast = 0;	//reload model frames back to the ready pose
	float shellTime = 0.5f;	//seconds per shell
	float exitTime = 0.4f;

	//placement, picked with preview renders of the game's camera (45 degree fov, near plane 0.3)
	float viewScale = 0.03f;	//file units -> eye space units
	vec3 offset;	//eye space position of the model origin (the mod's eye point)
	bool mirror = true;	//the mod mirrors its view models: puts the gun on the right
	float flashScale = 1.0f;	//size of the muzzle flash

	float bobX = 0.04f, bobY = 0.03f;	//weapon sway while walking, scaled by the camera's bob
	float flashTime = 0.1f;	//seconds the flash stays visible
	float raiseTime = 0.25f;	//seconds to come up after switching
	float raiseDrop = 0.85f;	//how far below its spot it starts: fully out of view (measured 0.76 for both guns)
	float lowered = 0;	//0..1: sinks out of view while the player dies (set by _Scene)

	bool firing = false;
	float flashTimer = 0;
	float raiseTimer = 0;
	bool reloading = false;	//phase != RL_NONE
	int phase = RL_NONE;
	float phaseTimer = 0;	//seconds left in the phase (or in the current shell)
	float riseTimer = 0;	//reload model coming back up after the dip out
	bool stopReq = false;	//fire pressed during a shell reload
	const char* sndOut = nullptr;	//sound for _Scene to play (and clear)
	float flashTip[3] = {0, 0, 0};	//barrel tip, gun file units (set in initWeapon)
	float flashMid[3] = {0, 0, 0};	//centre of the flash model, file units
};
