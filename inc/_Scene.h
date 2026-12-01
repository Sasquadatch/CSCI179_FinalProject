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
#include<_LoadShdr.h>

#define numObjs 14
#define numObjTypes 3
#define numBlt 20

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
		_LoadShdr* myShdr = new _LoadShdr();

		_ModelLoader* objMdls[numObjTypes];	//one model per object type
		_FallingObj myObjs[numObjs];
		_Bullets myBlt[numBlt];
		GLUquadric* quadric = nullptr;

		float dimX, dimY;

		float groundY = 0.0f;	//floor the player stands on
		float worldSize = 100.0f;	//size of the skybox
		float floorLevel = 0.4f;	//floor height as a fraction of the skybox height
		float skyTop = 0.0f;	//top of the skybox
		float walkRange = 45.0f;	//how far the player can walk from the center
		float dropRange = 40.0f;	//area the objects fall into
		int score = 0;
		bool musicOn = false;	//initGL runs again after the F1 toggle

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

		GLint viewPort[4];
		GLdouble mdlViewMat[16];
		GLdouble projViewMat[16];

		void newGame();	//reset player, objects and score
		void updateGame();	//movement, falling objects, bullets, collisions
		void drawGame();	//render the 3D world
		void shoot();	//fire a bullet from the eyes of the player
		void centerCursor(HWND);	//keep the mouse in the middle for mouse look
		void showScore();	//score on the window title

		static float deltaT;
		float a = 0.0;
		int h = 1;
	private:
		HWND hWndCopy = NULL;
		POINT mseCenter;	//window center in client coordinates
		bool mseSettling = false;	//drop the first mouse move after entering the game
};
