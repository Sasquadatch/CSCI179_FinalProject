#include "_Scene.h"
#include <string>

auto lTime = chrono::steady_clock::now();   //init time

    _Scene::_Scene(){   //constructor
        mse.x = mse.y = mse.z = 0;
        mseCenter.x = mseCenter.y = 0;

        for (int i = 0; i < numObjTypes; i++) objMdls[i] = new _ModelLoader();
    }
    _Scene::~_Scene(){  //destructor
        delete myKbMs;
        delete mySky;
        delete myCam;
        delete myLight;
        delete chkColl;
        delete mySnd;
        delete groundTex;
        delete stateMngr;

        for (int i = 0; i < numObjTypes; i++) delete objMdls[i];
        if (quadric) gluDeleteQuadric(quadric);
    }

GLint _Scene::initGL() {
    glewInit();

    glClearColor(0.0,0.0,0.0,1.0); //bckgrnd color
    glClearDepth(1.0);  //clear depth

    glEnable(GL_DEPTH_TEST);    //enable depth test
    glDepthFunc(GL_LEQUAL);     //type of depth

    glEnable(GL_LIGHTING);      //enable light
    glEnable(GL_LIGHT0);        //set light channel

    glEnable(GL_TEXTURE_2D);    //enable texture
    glEnable(GL_COLOR_MATERIAL);    //enable color

    myLight->setLight(GL_LIGHT0);

    //distance haze
    const float fogCol[4] = {0.65f, 0.75f, 0.85f, 1.0f};
    glFogi(GL_FOG_MODE, GL_LINEAR);
    glFogfv(GL_FOG_COLOR, fogCol);
    glFogf(GL_FOG_START, 40.0f);
    glFogf(GL_FOG_END, 170.0f);

    srand((unsigned int)time(NULL));

    if (!quadric) {
        quadric = gluNewQuadric();
        gluQuadricNormals(quadric, GLU_SMOOTH);
    }

    stateMngr->initState();     //menu pages

    mySky->initBox();
    mySky->myTex[0].loadTex("img/sky/front.jpg");
    mySky->myTex[1].loadTex("img/sky/back.jpg");
    mySky->myTex[2].loadTex("img/sky/top.jpg");
    mySky->myTex[3].loadTex("img/sky/bottom.jpg");
    mySky->myTex[4].loadTex("img/sky/left.jpg");
    mySky->myTex[5].loadTex("img/sky/right.jpg");

    //box the player walks in, floor raised so the horizon sits on the walls
    mySky->scl.x = mySky->scl.y = mySky->scl.z = worldSize;
    mySky->pos.x = 0;
    mySky->pos.y = groundY + worldSize * (0.5 - floorLevel);
    mySky->pos.z = 0;
    skyTop = groundY + worldSize * (1.0 - floorLevel);

    groundTex->loadTex("img/grass.jpg");

    //falling objects
    cout << "loading objects..." << endl;
    objMdls[0]->modelInit("mdl/cube.obj", "img/elmo.png");
    objMdls[1]->modelInit("mdl/sphere.obj", "img/elmo.png");
    objMdls[2]->modelInit("mdl/pyramid.obj", "img/elmo.png");
    cout << "objects loaded" << endl;

    if (!musicOn) {
        mySnd->playMusic("sound/elevator.mp3");
        musicOn = true;
    }

    // Initialize enemies
    for (int i = 0; i < numEnms; i++) {

        myEnms[i].initEnms(
            "img/StandardEnemy/IMP-Idle-walk1.png",
            "img/StandardEnemy/IMP-walk2.png",
            "img/StandardEnemy/IMP-walk3.png"
        );

        myEnms[i].active = true;

        myEnms[i].siz.x = 2.0f;
        myEnms[i].siz.y = 2.0f;
        myEnms[i].siz.z = 1.0f;
    }

    for (int i = 0; i < numEnemySlow; i++) {
        myEnmsSlow[i].initEnms(
            "img/SlowEnemy/CyberSkull-IDLE-Walk1.png",
            "img/SlowEnemy/CyberSkull-Walk2.png"
        );

        myEnmsSlow[i].active = true;

        myEnmsSlow[i].siz.x = 3.0f;
        myEnmsSlow[i].siz.y = 3.0f;
        myEnmsSlow[i].siz.z = 1.0f;

    }

    newGame();

    cout << "initGL done" << endl;

    return TRUE;
}

float _Scene::deltaT = 0;

void _Scene::reSize(GLint width, GLint height) {
    if (height == 0) height = 1;
    float aspectRatio = (GLfloat)width / (GLfloat)height;   //maintain sizing

    glViewport(0, 0, width, height);    //view window
    glMatrixMode(GL_PROJECTION);    //set projection
    glLoadIdentity();   //reset matrix

    gluPerspective(45, aspectRatio, 0.3, 200);  //projection settings, far enough for the skybox
    glMatrixMode(GL_MODELVIEW); //set model matrix
    glLoadIdentity();

    dimX = width;   //window size, used to map mouse clicks on the menus
    dimY = height;
}

void _Scene::drawScene() {
    glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);   //color & depth reset
    glLoadIdentity();
    //VVV Render Contents VVV

    auto cTime = chrono::steady_clock::now();
    chrono::duration<float>eTime = cTime - lTime;
    lTime = cTime;

    if (stateMngr->currentState == PLAYING) {   //time only moves while playing
        _Scene::deltaT = eTime.count();
        if (_Scene::deltaT > 0.05f) _Scene::deltaT = 0.05f;
    } else {
        _Scene::deltaT = 0.0f;  //game frozen behind the menus
    }

    if (stateMngr->currentState == PLAYING || stateMngr->currentState == POPUP_MENU) {
        if (stateMngr->currentState == PLAYING) updateGame();
        drawGame();
    }

    stateMngr->drawState();     //menu on top of the world
}

void _Scene::newGame() {

    killCount = 0;
    gameWon = false;

    myCam->camReset();
    for (int i = 0; i < 256; i++) myKbMs->keyHeld[i] = false;
    score = 0;

    for (int i = 0; i < numObjs; i++) myObjs[i].spawn(dropRange, groundY + 15, skyTop - 5, numObjTypes);
    for (int i = 0; i < numBlt; i++) myBlt[i].isLive = false;

    
    // the spawning enemies
    myEnms[0].pos.x = -4.0f;
    myEnms[0].pos.y = groundY;
    myEnms[0].pos.z = -8.0f;

    myEnms[1].pos.x = 0.0f;
    myEnms[1].pos.y = groundY;
    myEnms[1].pos.z = -12.0f;

    myEnms[2].pos.x = 4.0f;
    myEnms[2].pos.y = groundY;
    myEnms[2].pos.z = -8.0f;

    myEnms[3].pos.x = -6.0f;
    myEnms[3].pos.y = groundY;
    myEnms[3].pos.z = -15.0f;

    myEnms[4].pos.x = 6.0f;
    myEnms[4].pos.y = groundY;
    myEnms[4].pos.z = -15.0f;

    myEnmsSlow[0].pos.x = -8.0f;
    myEnmsSlow[0].pos.y = groundY;
    myEnmsSlow[0].pos.z = -15.0f;

    myEnmsSlow[1].pos.x = 8.0f;
    myEnmsSlow[1].pos.y = groundY;
    myEnmsSlow[1].pos.z = -15.0f;

    for (int i = 0; i < numEnms; i++) {
        myEnms[i].active = true;
        myEnms[i].actionTrigger = _Enemy::RUNL;
        myEnms[i].currentFrame = 1;
        myEnms[i].animTimer = 0;
        myEnms[i].respawnTimer = 0.0f;
    }

    for (int i = 0; i < numEnemySlow; i++) {
        myEnmsSlow[i].active = true;
        myEnmsSlow[i].health = 3;
        myEnmsSlow[i].respawnTimer = 0;
        myEnmsSlow[i].currentFrame = 0;
    }

    showScore();
}

void _Scene::updateGame() {
    myKbMs->keyPressed(myCam, _Scene::deltaT);

    //keep the player inside the skybox
    if (myCam->eye.x > walkRange) myCam->eye.x = walkRange;
    if (myCam->eye.x < -walkRange) myCam->eye.x = -walkRange;
    if (myCam->eye.z > walkRange) myCam->eye.z = walkRange;
    if (myCam->eye.z < -walkRange) myCam->eye.z = -walkRange;
    myCam->rotateXY();

    for (int i = 0; i < numObjs; i++) myObjs[i].update(_Scene::deltaT, groundY, skyTop, dropRange, numObjTypes);

    for (int i = 0; i < numBlt; i++) {
        myBlt[i].update(myBlt[i].dest, _Scene::deltaT);
        if (!myBlt[i].isLive) continue;

        for (int j = 0; j < numObjs; j++) {
            if (!myObjs[j].isLive) continue;

            if (chkColl->isSphereCollison(myBlt[i].pos, myObjs[j].pos, 0.2f, myObjs[j].radius, 0.0f)) {
                myObjs[j].isLive = false;   //object disappears, falls again later
                myObjs[j].respawnT = 1.5f;
                myBlt[i].isLive = false;
                myBlt[i].actionTrigger = myBlt[i].HIT;
                mySnd->playSnd("sound/bell.mp3");
                score++;
                showScore();
                break;
            }
        }

        if (!myBlt[i].isLive) continue;

        for (int j = 0; j < numEnms; j++) {

            if (!myEnms[j].active) continue;

            // Enemy collision center (middle of sprite)
            vec3 enemyCenter = myEnms[j].pos;
            enemyCenter.y += myEnms[j].siz.y * 0.5f;

            if (chkColl->isSphereCollison(
                myBlt[i].pos,
                enemyCenter,
                0.2f,
                0.8f,
                0.0f)) {

                // Enemy disappears
                myEnms[j].active = false;

                // Respawn after 2 seconds
                myEnms[j].respawnTimer = 2.0f;

                // Bullet disappears
                myBlt[i].isLive = false;
                myBlt[i].actionTrigger = myBlt[i].HIT;

                // Update score
                mySnd->playSnd("sound/bell.mp3");

                killCount++;
                score++;

                showScore();

                if (killCount >= maxKills) {
                    gameWon = true;
                    stateMngr->currentState = STAGE_CLEAR;
                }

                break;
            }
        }

        if (!myBlt[i].isLive) continue;

        for (int j = 0; j < numEnemySlow; j++) {

            if (!myEnmsSlow[j].active) continue;

            vec3 enemyCenter = myEnmsSlow[j].pos;
            enemyCenter.y += myEnmsSlow[j].siz.y * 0.5f;

            if (chkColl->isSphereCollison(
                myBlt[i].pos,
                enemyCenter,
                0.2f,
                1.2f,
                0.0f)) {

                // Remove one health point
                myEnmsSlow[j].takeHit();

                // Bullet disappears
                myBlt[i].isLive = false;
                myBlt[i].actionTrigger = myBlt[i].HIT;

                // Only award score when bulky enemy dies
                if (!myEnmsSlow[j].active) {
                    mySnd->playSnd("sound/bell.mp3");

                    killCount++;
                    score++;

                    showScore();

                    if (killCount >= maxKills) {
                        gameWon = true;
                        stateMngr->currentState = STAGE_CLEAR;
                    }
                }

                break;
            }
        }


    }

    float enemySpeed = 3.0f + (score * 0.2f);

    if (enemySpeed > 10.0f)
        enemySpeed = 10.0f;

    // Update and respawn enemies
    for (int i = 0; i < numEnms; i++) {

        // Check if enemy is dead
        if (!gameWon && !myEnms[i].active) {

            myEnms[i].respawnTimer -= _Scene::deltaT;

            // Respawn when timer reaches zero
            if (myEnms[i].respawnTimer <= 0.0f) {

                float angle =
                    (float)(rand() % 628) / 100.0f;

                float distance =
                    15.0f + (float)(rand() % 1000) / 100.0f;

                // Spawn around the player
                myEnms[i].pos.x =
                    myCam->eye.x + cos(angle) * distance;

                myEnms[i].pos.z =
                    myCam->eye.z + sin(angle) * distance;

                myEnms[i].pos.y = groundY;

                // Keep enemy inside the world
                if (myEnms[i].pos.x > walkRange)
                    myEnms[i].pos.x = walkRange;

                if (myEnms[i].pos.x < -walkRange)
                    myEnms[i].pos.x = -walkRange;

                if (myEnms[i].pos.z > walkRange)
                    myEnms[i].pos.z = walkRange;

                if (myEnms[i].pos.z < -walkRange)
                    myEnms[i].pos.z = -walkRange;

                // Activate enemy
                myEnms[i].active = true;
                myEnms[i].actionTrigger = _Enemy::RUNL;

                myEnms[i].currentFrame = 1;
                myEnms[i].animTimer = 0.0f;
            }
        }

        // Move enemy toward player
        if (myEnms[i].active) {
            myEnms[i].update(deltaT, myCam->eye, myCam->des, enemySpeed);
        }
    }

    float bulkySpeed = 1.5f;

    for (int i = 0; i < numEnemySlow; i++) {

        if (!gameWon && !myEnmsSlow[i].active) {
            
            myEnmsSlow[i].respawnTimer -= deltaT;

            if (myEnmsSlow[i].respawnTimer <= 0) {

                float angle = (float)(rand() % 628) / 100.0f;
                float distance = 20.0f + (float)(rand() % 1000) / 100.0f;

                myEnmsSlow[i].pos.x = myCam->eye.x + cos(angle) * distance;

                myEnmsSlow[i].pos.z = myCam->eye.z + sin(angle) * distance;

                myEnmsSlow[i].pos.y = groundY;

                myEnmsSlow[i].health = 3;

                myEnmsSlow[i].active = true;

                myEnmsSlow[i].currentFrame = 0;

                myEnmsSlow[i].animTimer = 0;


            }

        }

        if (myEnmsSlow[i].active) {
            myEnmsSlow[i].update(deltaT, myCam->eye, myCam->des, bulkySpeed);
        }

    }
}

void _Scene::drawGame() {
    myCam->SetupCam();

    const float sunPos[4] = {0.3f, 1.0f, 0.4f, 0.0f};   //sun fixed in the world
    glLightfv(GL_LIGHT0, GL_POSITION, sunPos);

    glDepthMask(GL_FALSE);
    mySky->drawBox();
    glDepthMask(GL_TRUE);

    glEnable(GL_FOG);

    //ground
    float half = worldSize / 2.0f;
    float tiles = 25.0f;
    groundTex->texBind();
    glColor3f(1.0, 1.0, 1.0);
    glBegin(GL_QUADS);
    glNormal3f(0, 1, 0);
    glTexCoord2f(0, 0);         glVertex3f(-half, groundY, -half);
    glTexCoord2f(0, tiles);     glVertex3f(-half, groundY, half);
    glTexCoord2f(tiles, tiles); glVertex3f(half, groundY, half);
    glTexCoord2f(tiles, 0);     glVertex3f(half, groundY, -half);
    glEnd();

    //shadows of the falling objects
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    for (int i = 0; i < numObjs; i++) myObjs[i].drawShadow(quadric, groundY);
    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_TEXTURE_2D);
    glEnable(GL_LIGHTING);

    for (int i = 0; i < numEnms; i++) {myEnms[i].drawEnms(deltaT);}
    for (int i = 0; i < numObjs; i++) myObjs[i].drawObj(objMdls[myObjs[i].type]);
    for (int i = 0; i < numBlt; i++) myBlt[i].drawBlt();
    for (int i = 0; i < numEnemySlow; i++) { myEnmsSlow[i].drawEnms(deltaT); }

    glDisable(GL_FOG);
}

void _Scene::shoot() {
    for (int i = 0; i < numBlt; i++) {
        if (myBlt[i].isLive) continue;

        //direction the player is facing
        vec3 dir;
        dir.x = (myCam->des.x - myCam->eye.x) / myCam->distance;
        dir.y = (myCam->des.y - myCam->eye.y) / myCam->distance;
        dir.z = (myCam->des.z - myCam->eye.z) / myCam->distance;

        vec3 src;
        src.x = myCam->eye.x + dir.x;
        src.y = myCam->eye.y + dir.y - 0.25;
        src.z = myCam->eye.z + dir.z;

        myBlt[i].dest.x = myCam->eye.x + dir.x * 100.0;
        myBlt[i].dest.y = myCam->eye.y + dir.y * 100.0;
        myBlt[i].dest.z = myCam->eye.z + dir.z * 100.0;
        myBlt[i].initBlt(src);
        break;
    }
}

void _Scene::centerCursor(HWND hWnd) {
    RECT rc;
    GetClientRect(hWnd, &rc);
    mseCenter.x = (rc.right - rc.left) / 2;
    mseCenter.y = (rc.bottom - rc.top) / 2;

    POINT pt = mseCenter;
    ClientToScreen(hWnd, &pt);
    SetCursorPos(pt.x, pt.y);
}

void _Scene::showScore() {
    if (!hWndCopy) return;
    string title = "Doom and Gloom" + to_string(score);
    SetWindowTextA(hWndCopy, title.c_str());
}

int _Scene::WndMsg(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    float mseX = (short)LOWORD(lParam);
    float mseY = (short)HIWORD(lParam);

    hWndCopy = hWnd;
    GameState prevState = stateMngr->currentState;

    switch (uMsg) {
        case WM_KEYDOWN:
            myKbMs->wparam = wParam;
            myKbMs->keyDown();
            if (!(lParam & 0x40000000))     //held key repeat must not flip the menus back and forth
                stateMngr->processInput(uMsg, wParam, mseX, mseY, dimX, dimY);
            break;
        case WM_KEYUP:
            myKbMs->wparam = wParam;
            myKbMs->keyUp();
            break;
        case WM_LBUTTONDOWN:
            stateMngr->processInput(uMsg, wParam, mseX, mseY, dimX, dimY);
            if (prevState == PLAYING) shoot();
            break;
        case WM_RBUTTONDOWN:
            break;
        case WM_LBUTTONUP:
        case WM_RBUTTONUP:
            break;
        case WM_MOUSEMOVE:
            if (prevState == PLAYING) {     //mouse look
                POINT pt;
                GetCursorPos(&pt);
                ScreenToClient(hWnd, &pt);

                double dx = pt.x - mseCenter.x;
                double dy = pt.y - mseCenter.y;

                if (mseSettling) {
                    mseSettling = false;
                    centerCursor(hWnd);
                } else if (dx != 0 || dy != 0) {
                    myKbMs->mouseMove(myCam, dx, dy);
                    centerCursor(hWnd);
                }
            }
            break;
    }

    //entering or leaving the game
    GameState newState = stateMngr->currentState;
    if (newState != prevState) {
        if (newState == PLAYING) {
            if (prevState == MAIN_MENU) newGame();  //fresh start from the menu
            centerCursor(hWnd);
            mseSettling = true;
            while (ShowCursor(FALSE) >= 0);     //hide pointer
        } else if (prevState == PLAYING) {
            while (ShowCursor(TRUE) < 0);       //show pointer in the menus
        }
    }
    return 0;
}

void _Scene::mseMap(int x, int y) {
    GLint viewPort[4];
    GLdouble mdlViewMat[16];
    GLdouble projViewMat[16];
    GLfloat winX, winY, winZ;

    glGetDoublev(GL_MODELVIEW_MATRIX, mdlViewMat);
    glGetDoublev(GL_PROJECTION_MATRIX, projViewMat);
    glGetIntegerv(GL_VIEWPORT, viewPort);

    winX = GLfloat(x);
    winY = GLfloat(viewPort[3] - y - 1);
    glReadPixels(int(winX), int(winY), 1, 1, GL_DEPTH_COMPONENT, GL_FLOAT, &winZ);

    gluUnProject(winX, winY, winZ, mdlViewMat, projViewMat, viewPort, &mse.x, &mse.y, &mse.z);

    //cout << mse.x << " " << mse.y << " " << mse.z << endl;
}
