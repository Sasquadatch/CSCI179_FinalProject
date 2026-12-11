#include "_GameState.h"

_GameState::_GameState() {
	currentState = LANDING;
}

_GameState::~_GameState() {
	delete landingPage;
	delete mainMenu;
	delete helpMenu;
	delete popupMenu;
	delete stageClearPage;
	delete gameOver;
	delete gameWin;

	delete btnNewGame;
	delete btnHelp;
	delete btnExit;
	delete btnResume;
	delete btnExitPopup;

	delete crosshair;
	delete hudPanel;
}

void _GameState::initState() {
	//load all images
	landingPage->initPanel("img/asset/landing.png");
	mainMenu->initPanel("img/asset/menu.png");
	helpMenu->initPanel("img/asset/help.png");

	popupMenu->initPanel("img/asset/popup.png");

	stageClearPage->initPanel("img/asset/progress.png");

	btnResume->initPanel("img/asset/ResumeGame.jpg");
	btnExitPopup->initPanel("img/asset/ExitButton.jpg");

	gameOver->initPanel("img/asset/gameover.png");
	gameWin->initPanel("img/asset/gamewin.png");

	gameOver->pos = { 0, 0, -4.5f };
	gameOver->scl = { 1, 1, 1 };

	gameWin->pos = { 0, 0, -4.5f };
	gameWin->scl = { 1, 1, 1 };

	crosshair->initPanel("img/asset/crosshair.png");

	float zLanding = -5.4f;
	float zMainMenu = -5.2f;
	float zHelpMenu = -5.0f;
	float zPopup = -4.8f;

	landingPage->pos = {0, 0, zLanding};	landingPage->scl = {1, 1, 1};
	mainMenu->pos = {0, 0, zMainMenu};	mainMenu->scl = {1, 1, 1};
	helpMenu->pos = {0, 0, zHelpMenu};	helpMenu->scl = {1, 1, 1};

	popupMenu->pos = {0, 0, zPopup};	popupMenu->scl = {0.6f, 0.6f, 1.0f};

	stageClearPage->pos = { 0, 0, -4.5f };
	stageClearPage->scl = { 1, 1, 1 };

	//main menu
	float menuRowY = -0.556f;

	btnNewGame->pos = { -0.636f, menuRowY, zMainMenu + 0.1f };
	btnNewGame->scl = { 0.216f, 0.244f, 1.0f };

	btnHelp->pos = { -0.006f, menuRowY, zMainMenu + 0.1f };
	btnHelp->scl = { 0.216f, 0.244f, 1.0f };

	btnExit->pos = { 0.614f, menuRowY, zMainMenu + 0.1f };
	btnExit->scl = { 0.176f, 0.269f, 1.0f };

	//popup menu
	float popupBtn = 0.15f;
	btnResume->pos = {-0.25f, -0.2f, zPopup + 0.1f};	btnResume->scl = {popupBtn, popupBtn, 1.0f};
	btnExitPopup->pos = {0.25f, -0.2f, zPopup + 0.1f};	btnExitPopup->scl = {popupBtn, popupBtn, 1.0f};

	crosshair->pos = {0, 0, zPopup};	crosshair->scl = {0.02f, 0.035f, 1.0f};

	hudPanel->initPanel("img/asset/hudmenu.png");
	hudPanel->pos = { 0.0f, -0.32f, -4.5f };
	hudPanel->scl = { 0.67f, 0.68f, 1.0f };
}

void _GameState::drawState() {
	//orthographic projection for the pages, -1..1 on both axes
	glMatrixMode(GL_PROJECTION);
	glPushMatrix();
	glLoadIdentity();
	glOrtho(-1.0, 1.0, -1.0, 1.0, -100.0, 100.0);

	glMatrixMode(GL_MODELVIEW);
	glPushMatrix();
	glLoadIdentity();

	glDisable(GL_DEPTH_TEST);
	glDisable(GL_LIGHTING);
	glEnable(GL_TEXTURE_2D);
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

	glColor3f(1.0, 1.0, 1.0);

	switch (currentState) {
	case LANDING:
		landingPage->drawPanel();
		break;
	case MAIN_MENU:
		mainMenu->drawPanel();
		break;
	case HELP_MENU:
		helpMenu->drawPanel();
		break;
	case PLAYING:
		hudPanel->drawPanel();
		crosshair->drawPanel();
		break;
	case POPUP_MENU:
		hudPanel->drawPanel();
		popupMenu->drawPanel();
		btnResume->drawPanel();
		btnExitPopup->drawPanel();
		break;
	case STAGE_CLEAR:
		stageClearPage->drawPanel();
		break;
	case GAME_OVER:
		gameOver->drawPanel();
		break;
	case GAME_WIN:
		gameWin->drawPanel();
		break;
	}

	glMatrixMode(GL_PROJECTION);
	glPopMatrix();
	glMatrixMode(GL_MODELVIEW);
	glPopMatrix();

	glDisable(GL_BLEND);
	glEnable(GL_DEPTH_TEST);
	glEnable(GL_LIGHTING);
}

void _GameState::drawHUD(int health, int mag, int reserve, bool infiniteReserve)
{
}


void _GameState::processInput(UINT uMsg, WPARAM wParam, float mseX, float mseY, float dimX, float dimY) {
	if (uMsg == WM_KEYDOWN) {

		if (currentState == LANDING) {
			if (wParam == VK_RETURN)
				currentState = MAIN_MENU;
		}
		else if (currentState == MAIN_MENU) {
			if (wParam == 'N') {
				currentState = PLAYING;
			}
			else if (wParam == 'H') {
				currentState = HELP_MENU;
			}
			else if (wParam == 'E') {
				PostQuitMessage(0);
			}
		}
		else if (currentState == HELP_MENU) {
			if (wParam == VK_ESCAPE)
				currentState = MAIN_MENU;
		}
		else if (currentState == PLAYING) {
			if (wParam == VK_ESCAPE)
				currentState = POPUP_MENU;
		}
		else if (currentState == POPUP_MENU) {
			if (wParam == VK_RETURN) {
				currentState = MAIN_MENU;
			}
			else if (wParam == VK_ESCAPE) {
				currentState = PLAYING;
			}
		}
		else if (currentState == STAGE_CLEAR) {
			if (wParam == VK_RETURN) {
				currentState = PLAYING;	//_Scene loads the next level
			}
		} else if (currentState == GAME_OVER) {
			currentState = PLAYING;
		} else if (currentState == GAME_WIN) {
			currentState = MAIN_MENU;
		}
	}

	else if (uMsg == WM_LBUTTONDOWN) {

		float uiX = (mseX / (dimX / 2.0f)) - 1.0f;
		float uiY = 1.0f - (mseY / (dimY / 2.0f));

		if (currentState == LANDING) {
			currentState = MAIN_MENU;
		}
		else if (currentState == MAIN_MENU) {
			if (btnNewGame->contains(uiX, uiY)) {
				currentState = PLAYING;
			}
			else if (btnHelp->contains(uiX, uiY)) {
				currentState = HELP_MENU;
			}
			else if (btnExit->contains(uiX, uiY)) {
				PostQuitMessage(0);
			}
		}
		else if (currentState == POPUP_MENU) {
			if (btnResume->contains(uiX, uiY)) {
				currentState = PLAYING;
			}
			else if (btnExitPopup->contains(uiX, uiY)) {
				currentState = MAIN_MENU;
			}
		} else if (currentState == STAGE_CLEAR) {
			currentState = PLAYING;	//_Scene loads the next level
		}
	}
}
