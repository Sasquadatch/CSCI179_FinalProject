#pragma once
#include<_Common.h>
#include<_Panel.h>

enum GameState {LANDING, MAIN_MENU, HELP_MENU, PLAYING, POPUP_MENU, STAGE_CLEAR, GAME_OVER, GAME_WIN};

class _GameState {
public:
	_GameState();
	~_GameState();

	GameState currentState = LANDING;

	_Panel* landingPage = new _Panel();
	_Panel* mainMenu = new _Panel();
	_Panel* helpMenu = new _Panel();
	_Panel* popupMenu = new _Panel();
	_Panel* stageClearPage = new _Panel();
	_Panel* gameOver = new _Panel();
	_Panel* gameWin = new _Panel();


	_Panel* btnNewGame = new _Panel();
	_Panel* btnHelp = new _Panel();
	_Panel* btnExit = new _Panel();
	_Panel* btnResume = new _Panel();
	_Panel* btnExitPopup = new _Panel();

	_Panel* crosshair = new _Panel();
	_Panel* hudPanel = new _Panel();

	void initState();
	void drawState();
	void drawHUD(int health, int mag, int reserve, bool infiniteReserve);
	void drawFade(float r, float g, float b, float a);	//full screen tint over the game
	void processInput(UINT uMsg, WPARAM wParam, float mseX, float mseY, float dimX, float dimY);

private:
	GLuint fontBase = 0;	//display lists for ASCII 32..127 (outline glyphs)
	GLYPHMETRICSFLOAT glyphs[96];	//per glyph advance, for centering

	void beginOrtho();	//-1..1 ortho, 2D drawing state
	void endOrtho();
	void drawText(const char* s, float cx, float baseY, float h);	//centered on cx, h = glyph height
};
