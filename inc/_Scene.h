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
#include<_Player.h>
#include<_Level.h>

#define numObjs 14
#define numObjTypes 3
#define numBlt 20
#define numDieSnds 3	//enemy death sounds to pick from
#define numEnms 12	//most 'g'/'s' cells in one level (level 2 has 9)
#define numEnemySlow 4	//most 'b' cells in one level (level 3 has 3)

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

		_ModelLoader* objMdls[numObjTypes];	//one model per object type
		_FallingObj myObjs[numObjs];
		_Bullets myBlt[numBlt];
		_Enemy myEnms[numEnms];
		_enemySlow myEnmsSlow[numEnemySlow];
		vec3 slowHome[numEnemySlow];	//spawn cell of each slow enemy in the current level
		vec3 enmHome[numEnms];	//spawn cell of each enemy in the current level
		int enmCount = 0;	//enemies placed by the current level ('g' and 's' cells)
		int slowCount = 0;	//slow enemies placed by the current level ('b' cells)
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
		bool musicOn = false;	//initGL runs again after the F1 toggle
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
		void pressBtn();	//F: start the teleport if standing on the exit and facing the button
		bool updateTeleport();	//count down, cancel when the player leaves the exit, true when it finished (stage clear)
		void playDieSnd();	//random enemy death sound
		void centerCursor(HWND);	//keep the mouse in the middle for mouse look
		void showScore();	//score on the window title

		static float deltaT;
	private:
		HWND hWndCopy = NULL;
		POINT mseCenter;	//window center in client coordinates
		bool mseSettling = false;	//drop the first mouse move after entering the game
};
