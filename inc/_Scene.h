#pragma once

#include<_Common.h>
#include<_KbMs.h>
#include<_TexLdr.h>
#include<_SkyBx.h>
#include<_Camera.h>
#include<chrono>
#include<_ModelLoader.h>
#include<_Light.h>
#include<_Collision.h>
#include<_Bullets.h>
#include<_Sounds.h>
#include<_GameState.h>
#include<_FallingObj.h>
#include<_Enemy.h>
#include<_enemySlow.h>
#include<_enemyFast.h>
#include<_Player.h>
#include<_Level.h>
#include<_Weapon.h>

#define numObjs 14
#define numObjTypes 3
#define numBlt 40	//room for a few shotgun blasts in the air (7 pellets each)
#define numWpn 2	//pistol, shotgun
#define numAmmoPck 10	//most 'a' cells (shell boxes) in one level (level 6 has 8)
#define numHealthPck 12	//most 'h' + 'm' cells (stimpacks + medikits) in one level (level 6 has 9)
#define numDieSnds 5	//demon death sounds to pick from
#define numMancDieSnds 3	//Mancubus death sounds to pick from
#define numImpDieSnds 4	//Imp death sounds to pick from
#define numEnms 24	//most 'g'/'s' cells in one level (level 6 has 21)
#define numEnemySlow 8	//most 'b' cells in one level (level 6 has 7)
#define numEnemyFast 12	

using namespace std;

class _Scene
{
	public:
		_Scene();
		virtual ~_Scene();

		_KbMs* myKbMs = new _KbMs();
		_SkyBx* mySky = new _SkyBx();
		_Camera* myCam = new _Camera();
		_Light* myLight = new _Light();
		_Collision* chkColl = new _Collision();
		_Sounds* mySnd = new _Sounds();
		_TexLdr* groundTex = new _TexLdr();
		_GameState* stateMngr = new _GameState();
		_Player* myPly = new _Player();
		_Level* myLvl = new _Level();
		_ModelLoader* keyMdl = new _ModelLoader();	//keycard that unlocks the exit
		_Weapon* myWpn[numWpn];	//first person weapons, index = weapon enum
		_Anim3D wpnPickMdl;	//shotgun lying on the floor
		_TexLdr wpnPickTex;

		_ModelLoader* objMdls[numObjTypes];	//one model per object type
		_FallingObj myObjs[numObjs];
		_Bullets myBlt[numBlt];
		_Enemy myEnms[numEnms];
		_enemySlow myEnmsSlow[numEnemySlow];
		_enemyFast myEnmsFast[numEnemyFast];
		vec3 slowHome[numEnemySlow];	//spawn cell of each slow enemy in the current level
		vec3 enmHome[numEnms];	//spawn cell of each enemy in the current level
		vec3 fastHome[numEnemyFast];
		int enmCount = 0;	//enemies placed by the current level ('g' and 's' cells)
		int slowCount = 0;	//slow enemies placed by the current level ('b' cells)
		int fastCount = 0;
		GLUquadric* quadric = nullptr;

		float dimX, dimY;

		float groundY = 0.0f;	//floor the player stands on
		float worldSize = 100.0f;	//size of the skybox
		float floorLevel = 0.4f;	//floor height as a fraction of the skybox height
		float skyTop = 0.0f;	//top of the skybox
		float walkRange = 45.0f;	//how far the player can walk from the center
		float dropRange = 40.0f;	//area the objects fall into
		int score = 0;
		int lastDieSnd = -1;	//last death sound played, so the same one doesn't repeat twice in a row
		int lastMancDieSnd = -1;	//same for the Mancubus
		int lastImpDieSnd = -1;	//same for the Imp
		float enemySndRange = 25.0f;	//enemies farther away than this make no sound
		float idleSndGap = 0.6f;	//shortest time between two growls from any enemies, keeps crowds from becoming noise
		float idleSndWait = 0;	//> 0: too soon for another growl
		bool musicOn = false;	//initGL runs again after the F1 toggle
		//keycard: drops where the last enemy dies, picking it up unlocks the exit button
		bool keySpawned = false;	//on the floor, waiting to be picked up
		bool hasKey = false;	//picked up: the exit button works
		vec3 keyPos;	//where it lies (floor height)
		vec3 lastKill;	//where the last enemy died, the key drops here
		float keySpin = 0;	//degrees, the key turns and bobs so it is easy to spot
		float keyH = 1.0;	//height of the keycard in world units
		float keyGrab = 1.5;	//pickup distance
		//weapons: the player starts with the pistol, the shotgun lies on a 'w' cell
		enum {PISTOL, SHOTGUN};
		bool hasWpn[numWpn] = {true, false};
		int curWpn = PISTOL;
		bool wpnSpawned = false;	//shotgun pickup waiting on the floor
		vec3 wpnPos;	//where it lies (floor height)
		float wpnLen = 1.4;	//length of the pickup model in world units
		//shell boxes on 'a' cells: the only way to get more shotgun ammo (it carries over between levels)
		_Anim3D ammoMdl;
		_TexLdr ammoTex;
		vec3 ammoPos[numAmmoPck];	//floor point of each box in the current level
		bool ammoLive[numAmmoPck];	//still on the floor
		int ammoCount = 0;	//boxes placed by the current level
		int shellsPerBox = 20;	//Doom's box of shells
		float ammoScale = 0.05f;	//Doom units -> world (the player's eyes are 41 Doom units up, 2 here)
		//health on 'h' cells (stimpack, common) and 'm' cells (medikit, rare)
		_Anim3D stimMdl, kitMdl;
		_TexLdr stimTex, kitTex;
		vec3 hpPos[numHealthPck];	//floor point of each pickup in the current level
		bool hpLive[numHealthPck];	//still on the floor
		bool hpKit[numHealthPck];	//true = medikit, false = stimpack
		int hpCount = 0;	//health pickups placed by the current level
		int stimHeal = 15;	//health from a stimpack
		int kitHeal = 60;	//health from a medikit
		int maxPlyHealth = 100;	//pickups never heal past this
		float stimScale = 2.5f * 0.05f;	//the mod's MODELDEF scale (2.5) times ammoScale
		float kitScale = 3.5f * 0.05f;	//the mod's MODELDEF scale (3.5) times ammoScale
		float tpTimer = 0;	//> 0 while the exit teleport is counting down
		float tpDelay = 3.0;	//seconds from pressing the button to the next level
		float tpSndLead = 1.4;	//teleport.wav starts this long before the level changes (its length)
		ISound* tpSnd = nullptr;	//playing teleport sound, stopped if the teleport is cancelled
		void stopTpSnd(bool);	//true = cut it off, false = let it finish

		GLint initGL();
		void reSize(GLint width, GLint height);
		void drawScene();

		int WndMsg(
			HWND	hWnd,			// Handle For This Window
			UINT	uMsg,			// Message For This Window
			WPARAM wParam,			// Additional Message Information
			LPARAM lParam			// Additional Message Information
		);

		void mseMap(int, int);	//x, y
		vec3 mse;

		void loadLevel(int);	//set up level n
		void newGame();	//reset player, objects and score
		void updateGame();	//movement, falling objects, bullets, collisions
		void drawGame();	//render the 3D world
		void shoot();	//fire a bullet from the eyes of the player
		int enemiesLeft();	//live enemies in the current level
		void updateKey();	//drop the key when the level is clear, pick it up
		void drawKey();
		void switchWpn(int);	//change weapon if the player has it
		void nextWpn();	//Q: next weapon the player has
		void updateWpnPickup();	//walk over the shotgun to take it
		void reloadWpn();	//R: reload the current weapon
		void drawWpnPickup();
		void updateAmmoPickups();	//walk over a shell box to take it
		void drawAmmoPickups();
		void updateHealthPickups();	//walk over a stimpack or medikit to take it
		void drawHealthPickups();
		void pressBtn();	//F: start the teleport if standing on the exit and facing the button
		bool updateTeleport();	//count down, cancel when the player leaves the exit, true when it finished (stage clear)
		void pushApart(vec3&, float, float, vec3&, float, float, float);	//a, a body rad, a wall rad, b, b body rad, b wall rad, share of the push a takes (0..1)
		void separateBodies();	//enemies out of each other and out of the player
		void pushPlayerOut();	//player out of the enemies
		void playDieSnd();	//random demon death sound
		void playEnemySnd(const char*, bool, vec3&);	//file, idle growl, enemy pos: quieter with distance
		void centerCursor(HWND);	//keep the mouse in the middle for mouse look
		void showScore();	//score on the window title
		void hurtPlayer(int);	//damage from an enemy: pain sound, or the death animation at 0
		void startDeath();	//health hit 0: begin the death animation
		bool updateDeath();	//fall and tip over, true when it finished (game over screen)
		void drawDeathFade();	//red flash, then fade to black

		static float deltaT;
	private:
		HWND hWndCopy = NULL;
		POINT mseCenter;	//window center in client coordinates
		bool mseSettling = false;	//drop the first mouse move after entering the game
};
