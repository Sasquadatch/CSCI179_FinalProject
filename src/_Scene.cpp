#include "_Scene.h"
#include <string>

auto lTime = chrono::steady_clock::now();   //init time

const char* dieSnd[numDieSnds] = {    //enemy death sounds, one is picked at random
    "sound/possessed death 1.wav",
    "sound/possessed death 2.wav",
    "sound/possessed death 3.wav"
};

    _Scene::_Scene(){   //constructor
        mse.x = mse.y = mse.z = 0;
        mseCenter.x = mseCenter.y = 0;

        for (int i = 0; i < numObjTypes; i++) objMdls[i] = new _ModelLoader();
        for (int i = 0; i < numWpn; i++) myWpn[i] = new _Weapon();
        wpnPos.x = wpnPos.y = wpnPos.z = 0;

        //pistol: Doom's is ~0.5 s per shot, one accurate bullet
        _Weapon* p = myWpn[PISTOL];
        p->name = "Pistol";
        p->sound = "sound/pistol.wav";
        p->fireFirst = 1; p->fireLast = 6;
        p->fireDelay = 0.45f;
        p->flashScale = 0.6f;
        p->magSize = 12;
        p->infiniteReserve = true;     //the pistol never runs dry, so the player is never stuck
        p->reloadTime = 1.3f;          //16 frame reload at ~12 fps
        p->reloadEndSound = "sound/pistol reload.wav";

        //shotgun: Doom's fires 7 pellets spread about 5.6 degrees left/right, ~1 s per shot
        _Weapon* g = myWpn[SHOTGUN];
        g->name = "Shotgun";
        g->sound = "sound/shotgun.wav";
        g->fireFirst = 1; g->fireLast = 14;    //fire + pump
        g->fireDelay = 0.9f;
        g->pellets = 7;
        g->spreadH = 5.6f;
        g->spreadV = 1.5f;
        g->magSize = 8;
        g->startReserve = 24;          //comes with the gun when it is picked up
        g->maxAmmo = 50;               //Doom's shell limit
        g->perShell = true;            //one shell at a time, like most Doom shotgun reloads
        g->loadFirst = 0; g->loadLast = 7;     //shotgunreload.md2: shell goes in at frames 6-7
        g->exitFirst = 8; g->exitLast = 12;    //back to the ready pose
        g->shellTime = 0.5f;
        g->exitTime = 0.4f;
        g->reloadDip = true;           //the reload's first frame doesn't match the idle pose
        g->reloadSound = "sound/shotgun reload.wav";     //each shell
        g->reloadEndSound = "sound/shotgun cock.wav";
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
        delete myPly;
        delete myLvl;
        delete keyMdl;
        for (int i = 0; i < numWpn; i++) delete myWpn[i];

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

    //mySky->initBox();
    //mySky->myTex[0].loadTex("img/sky/front.jpg");
    //mySky->myTex[1].loadTex("img/sky/back.jpg");
    //mySky->myTex[2].loadTex("img/sky/top.jpg");
    //mySky->myTex[3].loadTex("img/sky/bottom.jpg");
    //mySky->myTex[4].loadTex("img/sky/left.jpg");
    //mySky->myTex[5].loadTex("img/sky/right.jpg");

    //box the player walks in, floor raised so the horizon sits on the walls
    //mySky->scl.x = mySky->scl.y = mySky->scl.z = worldSize;
    //mySky->pos.x = 0;
    //mySky->pos.y = groundY + worldSize * (0.5 - floorLevel);
    //mySky->pos.z = 0;
    //skyTop = groundY + worldSize * (1.0 - floorLevel);

    //groundTex->loadTex("img/grass.jpg");
    myLvl->initLvl();   //wall and floor textures, before newGame loads level 1

    //pickup models (cube, sphere), used in M5
    cout << "loading objects..." << endl;
    //objMdls[0]->modelInit("mdl/cube.obj", "img/elmo.png");
    //objMdls[1]->modelInit("mdl/sphere.obj", "img/elmo.png");
    //objMdls[2]->modelInit("mdl/pyramid.obj", "img/elmo.png");
    keyMdl->modelInit("mdl/Keycard_FBX/keycard.fbx", "mdl/Keycard_FBX/Key1.png");
    myWpn[PISTOL]->initWeapon("mdl/Pistol/hud_pistol.md2", "mdl/Pistol/pistol.png",
                              "mdl/Shotgun/hud_shotgun_MF.md2", "mdl/Pistol/GENERICMF.png");
    myWpn[SHOTGUN]->initWeapon("mdl/Shotgun/hud_shotgun.md2", "mdl/Shotgun/hud_shotgun1.png",
                               "mdl/Shotgun/hud_shotgun_MF.md2", "mdl/Shotgun/SHOTGUNMF.png");
    myWpn[PISTOL]->initReload("mdl/Pistol/pistolreload.md2", "mdl/Pistol/pistol.png");    //unused by the mod itself
    myWpn[SHOTGUN]->initReload("mdl/Shotgun/shotgunreload.md2", "mdl/Shotgun/hud_shotgun1.png");
    wpnPickTex.loadTex("mdl/Shotgun/Gshotgun.png");
    wpnPickMdl.modelInit("mdl/Shotgun/Gshotgun.md2", wpnPickTex.tex);
    ammoTex.loadTex("mdl/Ammo/Shellbox.png");
    ammoMdl.modelInit("mdl/Ammo/Shellbox.md2", ammoTex.tex);    //origin on the floor
    ammoMdl.setScale(ammoScale);
    if (wpnPickMdl.md2) {
        float len = wpnPickMdl.md2->maxB[0] - wpnPickMdl.md2->minB[0];    //lies along X
        if (len > 0.0001f) wpnPickMdl.setScale(wpnLen / len);
    }
    cout << "objects loaded" << endl;

    if (!musicOn) {
        mySnd->playMusic("sound/E1M1.mp3");
        musicOn = true;
    }

    // Initialize enemies
    for (int i = 0; i < numEnms; i++) {
        myEnms[i].initModel("mdl/Demon/Demon.md2", "mdl/Demon/Skindemon.png",
            "mdl/Demon/Demondie.md2", "mdl/Demon/Skindemondie.png");

        myEnms[i].active = true;

        myEnms[i].siz.x = 2.0f;    //uniform: the model is 1 unit tall, so this makes it 2
        myEnms[i].siz.y = 2.0f;
        myEnms[i].siz.z = 2.0f;
    }

    for (int i = 0; i < numEnemySlow; i++) {
        myEnmsSlow[i].initModel("mdl/Mancubus/");

        myEnmsSlow[i].active = true;

        myEnmsSlow[i].siz.x = 2.25f;    //24 of 32 drawn rows: keeps the pixels square at 3 high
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

        if (stateMngr->currentState == PLAYING)
            updateGame();

        if (stateMngr->currentState == PLAYING ||
            stateMngr->currentState == POPUP_MENU)
            drawGame();
    }

    stateMngr->drawState();     //menu on top of the world
}

void _Scene::loadLevel(int n) {
    myWpn[PISTOL]->refill(0);  //fresh pistol magazine (unlimited reserve); shotgun ammo carries over
    myPly->fireTimer = 0;
    for (int i = 0; i < numWpn; i++) myWpn[i]->reset();     //weapons back to idle, no flash left over
    wpnSpawned = false;     //placed again below if the level has a 'w' cell
    for (int i = 0; i < numBlt; i++) myBlt[i].isLive = false;
    tpTimer = 0;    //a teleport in progress never carries over
    keySpawned = false;     //every level needs its own key
    hasKey = false;
    stopTpSnd(true);

    myLvl->loadLvl(n);

    myCam->camReset();      //eye height, jump and bob back to rest
    for (int i = 0; i < 256; i++) myKbMs->keyHeld[i] = false;

    enmCount = 0;
    ammoCount = 0;
    slowCount = 0;
    for (int r = 0; r < myLvl->mapH; r++) {
        for (int c = 0; c < myLvl->mapW; c++) {
            switch (myLvl->map[r][c]) {
            case 'P': {
                vec3 p = myLvl->cellPos(c, r);
                myCam->eye.x = p.x;
                myCam->eye.z = p.z;
                lastKill = p;   //a level without enemies drops its key at the start
                break;
            }
            case 'g': case 's':     //sprite enemy (shooter uses it until M4)
                if (enmCount >= numEnms) {
                    cout << "Level " << n + 1 << ": more enemies than numEnms (" << numEnms << "), extra ignored" << endl;
                    break;
                }
                enmHome[enmCount] = myLvl->cellPos(c, r);
                enmHome[enmCount].y = groundY;
                enmCount++;
                break;
            case 'w':   //shotgun pickup, only if the player doesn't have it yet
                if (!hasWpn[SHOTGUN]) {
                    wpnSpawned = true;
                    wpnPos = myLvl->cellPos(c, r);
                    wpnPos.y = groundY;
                }
                break;
            case 'a':   //shell box
                if (ammoCount >= numAmmoPck) {
                    cout << "Level " << n + 1 << ": more 'a' cells than numAmmoPck (" << numAmmoPck << "), extra ignored" << endl;
                    break;
                }
                ammoPos[ammoCount] = myLvl->cellPos(c, r);
                ammoPos[ammoCount].y = groundY;
                ammoLive[ammoCount] = true;
                ammoCount++;
                break;
            case 'b':   //brute: the slow 3-hit enemy
                if (slowCount >= numEnemySlow) {
                    cout << "Level " << n + 1 << ": more 'b' cells than numEnemySlow (" << numEnemySlow << "), extra ignored" << endl;
                    break;
                }
                slowHome[slowCount] = myLvl->cellPos(c, r);
                slowHome[slowCount].y = groundY;
                slowCount++;
                break;
            }
        }
    }

    for (int i = 0; i < numEnms; i++) {    //enemies without a spawn cell stay off
        myEnms[i].active = (i < enmCount);
        if (i < enmCount) myEnms[i].pos = enmHome[i];
        myEnms[i].dying = false;    //no corpses carried into the next level
        myEnms[i].setState(_Enemy::RUNL);
        myEnms[i].currentFrame = 1;
        myEnms[i].animTimer = 0;
        myEnms[i].respawnTimer = 0.0f;
    }

    for (int i = 0; i < numEnemySlow; i++) {    //slow enemies without a spawn cell stay off
        myEnmsSlow[i].active = (i < slowCount);
        if (i < slowCount) myEnmsSlow[i].pos = slowHome[i];
        myEnmsSlow[i].health = 3;
        myEnmsSlow[i].respawnTimer = 0;
        myEnmsSlow[i].currentFrame = 0;
        myEnmsSlow[i].resetModel();    //alive again: no corpse, walking
    }

    myCam->rot.x = 135;    //face into the first room
    myCam->rot.y = 0;
    myCam->rotateXY();

    myPly->pos.x = myCam->eye.x;
    myPly->pos.y = groundY;
    myPly->pos.z = myCam->eye.z;

    showScore();
}

void _Scene::newGame() {
    score = 0;

    myPly->health = 100;
    myPly->isLive = true;
    myPly->hurtTimer = 0;

    hasWpn[PISTOL] = true;     //start with the pistol only
    hasWpn[SHOTGUN] = false;
    myWpn[SHOTGUN]->mag = 0;   //no shells until the shotgun or a box is picked up
    myWpn[SHOTGUN]->reserve = 0;
    curWpn = PISTOL;

    loadLevel(0);   //also reloads the pistol, resets fire delay, bullets and places the pickups
}

void _Scene::updateGame() {
    float oldX = myCam->eye.x;
    float oldZ = myCam->eye.z;
    myKbMs->keyPressed(myCam, _Scene::deltaT);    //WASD, sprint, jump, arrow keys
    float newX = myCam->eye.x;
    float newZ = myCam->eye.z;

    myCam->eye.x = oldX;    //undo, then apply each axis only if it is free
    myCam->eye.z = oldZ;
    if (!myLvl->isBlocked(newX, oldZ, myPly->radius)) myCam->eye.x = newX;
    else myCam->velX = 0;   //wall eats the momentum on that axis
    if (!myLvl->isBlocked(myCam->eye.x, newZ, myPly->radius)) myCam->eye.z = newZ;
    else myCam->velZ = 0;
    pushPlayerOut();    //enemies are solid: slide around them like a wall
    myCam->rotateXY();

    if (updateTeleport()) return;   //stage clear screen is up, the world stays frozen

    if (myPly->fireTimer > 0) myPly->fireTimer -= _Scene::deltaT;

    // Damage cooldown
    if (myPly->hurtTimer > 0) {
        myPly->hurtTimer -= _Scene::deltaT;

        if (myPly->hurtTimer < 0)
            myPly->hurtTimer = 0;
    }

    for (int i = 0; i < numBlt; i++) {
        if (!myBlt[i].isLive) continue;

        //move in steps of at most 1 unit so fast bullets can't skip through walls or enemies
        int steps = (int)(myBlt[i].speed * _Scene::deltaT) + 1;
        float stepT = _Scene::deltaT / steps;

        for (int s = 0; s < steps && myBlt[i].isLive; s++) {
            myBlt[i].update(stepT);
            if (!myBlt[i].isLive) break;

            if (myLvl->isWall(myBlt[i].pos.x, myBlt[i].pos.z) ||
                myBlt[i].pos.y < groundY || myBlt[i].pos.y > wallH) {
                myBlt[i].isLive = false;    //hit wall, floor, or left over the top of the walls
                myBlt[i].actionTrigger = myBlt[i].HIT;
                break;
            }

            //enemy hits (sprite enemies until milestone 4)
            for (int j = 0; j < numEnms; j++) {

                if (!myEnms[j].active) continue;

                // Enemy collision center (middle of sprite)
                vec3 enemyCenter = myEnms[j].pos;
                enemyCenter.y += myEnms[j].siz.y * 0.5f;

                if (chkColl->isSphereCollison(
                    myBlt[i].pos,
                    enemyCenter,
                    myBlt[i].radius,
                    0.8f,
                    0.0f)) {

                    // Enemy dies for the rest of the level
                    myEnms[j].kill();    //death animation; still counts as dead (active = false)
                    lastKill = myEnms[j].pos;

                    // Bullet disappears
                    myBlt[i].isLive = false;
                    myBlt[i].actionTrigger = myBlt[i].HIT;

                    // Update score
                    playDieSnd();   //one of three death sounds

                    score++;
                    showScore();

                    break;
                }
            }
            if (!myBlt[i].isLive) break;

            //slow enemy hits: upright cylinder that matches the visible body
            for (int j = 0; j < numEnemySlow; j++) {

                if (!myEnmsSlow[j].active) continue;

                float dx = myBlt[i].pos.x - myEnmsSlow[j].pos.x;
                float dz = myBlt[i].pos.z - myEnmsSlow[j].pos.z;
                float r = myEnmsSlow[j].hitRad + myBlt[i].radius;
                float h = myBlt[i].pos.y - myEnmsSlow[j].pos.y;

                if (dx * dx + dz * dz < r * r && h >= 0 && h <= myEnmsSlow[j].hitH) {

                    // Remove one health point
                    myEnmsSlow[j].takeHit();

                    // Bullet disappears
                    myBlt[i].isLive = false;
                    myBlt[i].actionTrigger = myBlt[i].HIT;

                    // Only award score when bulky enemy dies
                    if (!myEnmsSlow[j].active) {
                        lastKill = myEnmsSlow[j].pos;
                        mySnd->playSnd("sound/cacodemon death.wav");

                        score++;
                        showScore();
                    }

                    break;
                }
            }
        }
    }

    float enemySpeed = 3.0f + (score * 0.2f);

    if (enemySpeed > 10.0f)
        enemySpeed = 10.0f;

    // Move enemies (a dead enemy stays dead: each level has a fixed set)
    for (int i = 0; i < enmCount; i++) {   //only enemies the level placed

        // Move enemy toward player
        if (myEnms[i].active) {
            float ox = myEnms[i].pos.x;
            float oz = myEnms[i].pos.z;
            myEnms[i].update(deltaT, myCam->eye, myCam->des, enemySpeed);
            float nx = myEnms[i].pos.x;
            float nz = myEnms[i].pos.z;

            myEnms[i].pos.x = ox;   //same wall slide as the player
            myEnms[i].pos.z = oz;
            if (!myLvl->isBlocked(nx, oz, 0.5f)) myEnms[i].pos.x = nx;
            if (!myLvl->isBlocked(myEnms[i].pos.x, nz, 0.5f)) myEnms[i].pos.z = nz;
        }
    }

    // Regular enemy contact damage
    for (int i = 0; i < enmCount; i++) {

        if (!myEnms[i].active) continue;

        float dx = myCam->eye.x - myEnms[i].pos.x;
        float dz = myCam->eye.z - myEnms[i].pos.z;

        float distance = sqrt(dx * dx + dz * dz);

        if (distance < 1.3f && myPly->hurtTimer <= 0 && myPly->isLive) {
            myPly->hurt(10);  // 10 damage per hit
            showScore();
        }
    }

    float bulkySpeed = 1.5f;

    for (int i = 0; i < slowCount; i++) {

        if (myEnmsSlow[i].active) {
            float ox = myEnmsSlow[i].pos.x;
            float oz = myEnmsSlow[i].pos.z;
            myEnmsSlow[i].update(deltaT, myCam->eye, myCam->des, bulkySpeed);
            float nx = myEnmsSlow[i].pos.x;
            float nz = myEnmsSlow[i].pos.z;
            float wr = myEnmsSlow[i].wallRad;

            myEnmsSlow[i].pos.x = ox;   //same wall slide as the player
            myEnmsSlow[i].pos.z = oz;
            if (!myLvl->isBlocked(nx, oz, wr)) myEnmsSlow[i].pos.x = nx;
            if (!myLvl->isBlocked(myEnmsSlow[i].pos.x, nz, wr)) myEnmsSlow[i].pos.z = nz;
        }
    }

    separateBodies();   //no two enemies in the same spot, none inside the player

    // Bulky enemy contact damage
    for (int i = 0; i < slowCount; i++) {

        if (!myEnmsSlow[i].active) continue;

        float dx = myCam->eye.x - myEnmsSlow[i].pos.x;
        float dz = myCam->eye.z - myEnmsSlow[i].pos.z;

        float distance = sqrt(dx * dx + dz * dz);

        if (distance < myEnmsSlow[i].hitRad + myPly->radius &&
            myPly->hurtTimer <= 0 && myPly->isLive) {

            myPly->hurt(20);  // 20 damage per hit
            showScore();
        }
    }

    // Check if the player has died
    if (myPly->health <= 0) {
        myPly->health = 0;
        myPly->isLive = false;

        stateMngr->currentState = GAME_OVER;

        while (ShowCursor(TRUE) < 0);

        for (int i = 0; i < 256; i++)
            myKbMs->keyHeld[i] = false;

        return;
    }

    updateKey();
    updateWpnPickup();
    updateAmmoPickups();

    _Weapon* w = myWpn[curWpn];
    if (w->updateWeapon(_Scene::deltaT)) showScore();     //reload, auto reload on an empty magazine
    if (w->sndOut) {   //reload sound the weapon asked for
        mySnd->playSnd(w->sndOut);
        w->sndOut = nullptr;
    }

    myPly->pos.x = myCam->eye.x;    //the camera is the player
    myPly->pos.y = groundY;
    myPly->pos.z = myCam->eye.z;
}

void _Scene::drawGame() {
    myCam->SetupCam();

    const float sunPos[4] = {0.3f, 1.0f, 0.4f, 0.0f};   //sun fixed in the world
    glLightfv(GL_LIGHT0, GL_POSITION, sunPos);

    if (myLvl->roofOn) {    //indoors: dark fog fades far corridors to black, like Doom's light falloff
        const float darkCol[4] = {0.02f, 0.02f, 0.03f, 1.0f};
        glFogfv(GL_FOG_COLOR, darkCol);
        glFogf(GL_FOG_START, 20.0f);
        glFogf(GL_FOG_END, 90.0f);
    } else {    //open sky: the original haze
        const float fogCol[4] = {0.65f, 0.75f, 0.85f, 1.0f};
        glFogfv(GL_FOG_COLOR, fogCol);
        glFogf(GL_FOG_START, 40.0f);
        glFogf(GL_FOG_END, 170.0f);

        mySky->pos.x = myCam->eye.x;    //sky follows the camera
        mySky->pos.z = myCam->eye.z;
        glDepthMask(GL_FALSE);
        mySky->drawBox();
        glDepthMask(GL_TRUE);
    }

    glEnable(GL_FOG);

    myLvl->drawLvl();   //floor, walls, roof and exit tile

    for (int i = 0; i < numEnms; i++) {myEnms[i].drawEnms(deltaT);}
    for (int i = 0; i < numBlt; i++) myBlt[i].drawBlt();
    for (int i = 0; i < numEnemySlow; i++) { myEnmsSlow[i].drawEnms(deltaT); }
    drawKey();
    drawWpnPickup();
    drawAmmoPickups();

    glDisable(GL_FOG);

    myWpn[curWpn]->drawWeapon(deltaT, myCam);    //last: drawn on top of the world, fixed to the camera
}

void _Scene::shoot() {
    _Weapon* w = myWpn[curWpn];
    if (w->reloading) {    //shotgun: stop loading after this shell, then it can fire
        w->stopReload();
        return;
    }
    if (myPly->fireTimer > 0 || !w->canFire()) return;    //empty magazine reloads by itself (updateGame)

    vec3 aim;    //direction the player is facing
    aim.x = (myCam->des.x - myCam->eye.x) / myCam->distance;
    aim.y = (myCam->des.y - myCam->eye.y) / myCam->distance;
    aim.z = (myCam->des.z - myCam->eye.z) / myCam->distance;

    vec3 src;    //a little in front of and below the eye
    src.x = myCam->eye.x + aim.x * 0.5;
    src.y = myCam->eye.y + aim.y * 0.5 - 0.25;
    src.z = myCam->eye.z + aim.z * 0.5;

    //where the gun's muzzle is on screen, as a world point just past the near plane: the tracers start there
    float me[3];
    w->muzzleEye(me);
    float k = (me[2] < -0.001f) ? 0.6f / -me[2] : 0.0f;    //same pixel on screen, 0.6 in front of the eye
    float rx = -aim.z, rz = aim.x;    //camera right = aim x (0, 1, 0), level
    float rl = sqrt(rx * rx + rz * rz);
    if (rl > 0.0001f) { rx /= rl; rz /= rl; }
    float ux = -rz * aim.y, uy = rz * aim.x - rx * aim.z, uz = rx * aim.y;    //camera up = right x aim
    vec3 muz;
    muz.x = myCam->eye.x + (rx * me[0] + ux * me[1] - aim.x * me[2]) * k;
    muz.y = myCam->eye.y + (uy * me[1] - aim.y * me[2]) * k;
    muz.z = myCam->eye.z + (rz * me[0] + uz * me[1] - aim.z * me[2]) * k;

    int fired = 0;
    for (int i = 0; i < numBlt && fired < w->pellets; i++) {
        if (myBlt[i].isLive) continue;

        //each pellet gets its own random turn left/right and up/down (same formula as _Camera::rotateXY)
        vec3 dir = aim;
        if (w->spreadH > 0 || w->spreadV > 0) {
            float yaw = (myCam->rot.x + w->spreadH * (2.0f * rand() / RAND_MAX - 1.0f)) * PI / 180.0;
            float pitch = (myCam->rot.y + w->spreadV * (2.0f * rand() / RAND_MAX - 1.0f)) * PI / 180.0;
            dir.x = cos(pitch) * sin(yaw);
            dir.y = sin(pitch);
            dir.z = -cos(pitch) * cos(yaw);
        }

        myBlt[i].fire(src, dir);
        myBlt[i].visOff.x = muz.x - src.x;    //tracer drawn from the muzzle, hits still from src
        myBlt[i].visOff.y = muz.y - src.y;
        myBlt[i].visOff.z = muz.z - src.z;
        fired++;
    }
    if (fired == 0) return;    //every bullet still in the air

    w->mag--;     //one round per shot, not per pellet
    myPly->fireTimer = w->fireDelay;   //Doom style: one shot per fire animation
    w->fire();
    mySnd->playSnd(w->sound);
    showScore();
}

void _Scene::reloadWpn() {
    _Weapon* w = myWpn[curWpn];
    if (!w->startReload()) return;     //full, already reloading, mid shot or no reserve
    if (w->sndOut) {
        mySnd->playSnd(w->sndOut);
        w->sndOut = nullptr;
    }
    showScore();
}

void _Scene::switchWpn(int n) {
    if (n < 0 || n >= numWpn || !hasWpn[n] || n == curWpn) return;
    curWpn = n;
    myWpn[n]->raise();     //comes up from below the screen, can't fire until it's up
    showScore();
}

void _Scene::nextWpn() {
    for (int k = 1; k < numWpn; k++) {
        int n = (curWpn + k) % numWpn;
        if (hasWpn[n]) { switchWpn(n); return; }
    }
}

void _Scene::updateWpnPickup() {
    if (!wpnSpawned) return;
    float dx = myCam->eye.x - wpnPos.x;
    float dz = myCam->eye.z - wpnPos.z;
    if (dx * dx + dz * dz < keyGrab * keyGrab) {
        wpnSpawned = false;
        hasWpn[SHOTGUN] = true;
        myWpn[SHOTGUN]->mag = myWpn[SHOTGUN]->magSize;    //comes loaded, plus a few boxes worth (keeps shells from earlier boxes)
        myWpn[SHOTGUN]->addAmmo(myWpn[SHOTGUN]->startReserve);
        switchWpn(SHOTGUN);    //Doom switches to a new weapon right away
        mySnd->playSnd("sound/shotgun cock.wav");
        showScore();
    }
}

void _Scene::updateAmmoPickups() {
    for (int i = 0; i < ammoCount; i++) {
        if (!ammoLive[i]) continue;
        float dx = myCam->eye.x - ammoPos[i].x;
        float dz = myCam->eye.z - ammoPos[i].z;
        if (dx * dx + dz * dz >= keyGrab * keyGrab) continue;

        //shells can be picked up before the shotgun (Doom does the same); a full player leaves the box
        if (myWpn[SHOTGUN]->addAmmo(shellsPerBox) == 0) continue;
        ammoLive[i] = false;
        mySnd->playSnd("sound/item up.wav");
        showScore();
    }
}

void _Scene::drawAmmoPickups() {
    if (!ammoMdl.md2) return;
    for (int i = 0; i < ammoCount; i++) {
        if (!ammoLive[i]) continue;
        glPushMatrix();
        glTranslatef(ammoPos[i].x, ammoPos[i].y, ammoPos[i].z);    //sits on the floor
        glRotatef(keySpin, 0, 1, 0);   //turns slowly so it catches the eye
        glColor4f(1, 1, 1, 1);
        ammoMdl.display(_Scene::deltaT);
        glPopMatrix();
    }
}

void _Scene::drawWpnPickup() {
    if (!wpnSpawned || !wpnPickMdl.md2) return;

    glPushMatrix();
    glTranslatef(wpnPos.x, wpnPos.y + 0.5 + 0.15 * sin(keySpin * PI / 90.0) - wpnPickMdl.minY(), wpnPos.z);    //floats and bobs like the key
    glRotatef(keySpin, 0, 1, 0);
    glColor4f(1, 1, 1, 1);
    wpnPickMdl.display(_Scene::deltaT);
    glPopMatrix();
}

void _Scene::pushApart(vec3& a, float ra, float wra, vec3& b, float rb, float wrb, float share) {
    float dx = b.x - a.x;
    float dz = b.z - a.z;
    float minD = ra + rb;
    float d2 = dx * dx + dz * dz;
    if (d2 >= minD * minD) return;  //not touching

    float d = sqrt(d2);
    float nx, nz;
    if (d < 0.0001f) { nx = 1; nz = 0; d = 0; }    //same spot: pick a side
    else { nx = dx / d; nz = dz / d; }
    float overlap = minD - d;

    //a moves back by its share, b forward by the rest; each axis only if it stays out of the walls
    float ax = a.x - nx * overlap * share;
    float az = a.z - nz * overlap * share;
    if (share > 0) {
        if (!myLvl->isBlocked(ax, a.z, wra)) a.x = ax;
        if (!myLvl->isBlocked(a.x, az, wra)) a.z = az;
    }
    float bx = b.x + nx * overlap * (1 - share);
    float bz = b.z + nz * overlap * (1 - share);
    if (share < 1) {
        if (!myLvl->isBlocked(bx, b.z, wrb)) b.x = bx;
        if (!myLvl->isBlocked(b.x, bz, wrb)) b.z = bz;
    }
}

void _Scene::separateBodies() {
    for (int pass = 0; pass < 2; pass++) {  //a second pass settles crowds where one push lands in another enemy
        for (int i = 0; i < enmCount; i++) {
            if (!myEnms[i].active) continue;
            for (int j = i + 1; j < enmCount; j++) {
                if (!myEnms[j].active) continue;
                pushApart(myEnms[i].pos, myEnms[i].bodyRad, 0.5f, myEnms[j].pos, myEnms[j].bodyRad, 0.5f, 0.5f);
            }
            for (int j = 0; j < slowCount; j++) {  //the brute is heavy: the demon gets most of the push
                if (!myEnmsSlow[j].active) continue;
                pushApart(myEnms[i].pos, myEnms[i].bodyRad, 0.5f, myEnmsSlow[j].pos, myEnmsSlow[j].bodyRad, myEnmsSlow[j].wallRad, 0.8f);
            }
        }
        for (int i = 0; i < slowCount; i++) {
            if (!myEnmsSlow[i].active) continue;
            for (int j = i + 1; j < slowCount; j++) {
                if (!myEnmsSlow[j].active) continue;
                pushApart(myEnmsSlow[i].pos, myEnmsSlow[i].bodyRad, myEnmsSlow[i].wallRad, myEnmsSlow[j].pos, myEnmsSlow[j].bodyRad, myEnmsSlow[j].wallRad, 0.5f);
            }
        }
    }

    //the player doesn't get shoved: enemies step back out of the player
    for (int i = 0; i < enmCount; i++)
        if (myEnms[i].active) pushApart(myCam->eye, myPly->radius, myPly->radius, myEnms[i].pos, myEnms[i].bodyRad, 0.5f, 0.0f);
    for (int i = 0; i < slowCount; i++)
        if (myEnmsSlow[i].active) pushApart(myCam->eye, myPly->radius, myPly->radius, myEnmsSlow[i].pos, myEnmsSlow[i].bodyRad, myEnmsSlow[i].wallRad, 0.0f);
}

void _Scene::pushPlayerOut() {
    for (int i = 0; i < enmCount; i++)
        if (myEnms[i].active) pushApart(myCam->eye, myPly->radius, myPly->radius, myEnms[i].pos, myEnms[i].bodyRad, 0.5f, 1.0f);
    for (int i = 0; i < slowCount; i++)
        if (myEnmsSlow[i].active) pushApart(myCam->eye, myPly->radius, myPly->radius, myEnmsSlow[i].pos, myEnmsSlow[i].bodyRad, myEnmsSlow[i].wallRad, 1.0f);
}

int _Scene::enemiesLeft() {
    int n = 0;
    for (int i = 0; i < enmCount; i++) if (myEnms[i].active) n++;
    for (int i = 0; i < slowCount; i++) if (myEnmsSlow[i].active) n++;
    return n;
}

void _Scene::updateKey() {
    keySpin += 90.0 * _Scene::deltaT;
    if (keySpin > 360) keySpin -= 360;

    if (!keySpawned && !hasKey && enemiesLeft() == 0) {     //level clear: drop the key
        keySpawned = true;
        keyPos = lastKill;
        keyPos.y = groundY;
        mySnd->playSnd("sound/shotgun cock.wav");
        showScore();
    }

    if (keySpawned) {
        float dx = myCam->eye.x - keyPos.x;
        float dz = myCam->eye.z - keyPos.z;
        if (dx * dx + dz * dz < keyGrab * keyGrab) {
            keySpawned = false;
            hasKey = true;
            myLvl->exitOpen = true;     //exit tile turns green
            mySnd->playSnd("sound/weapon up.wav");
            showScore();
        }
    }
}

void _Scene::drawKey() {
    if (!keySpawned || !keyMdl->scene) return;

    aiVector3D sz = keyMdl->bbMax - keyMdl->bbMin;
    aiVector3D mid = (keyMdl->bbMin + keyMdl->bbMax) * 0.5f;
    float tallest = sz.x;   //largest side becomes keyH
    if (sz.y > tallest) tallest = sz.y;
    if (sz.z > tallest) tallest = sz.z;
    if (tallest < 0.0001f) return;

    glPushMatrix();
    glTranslatef(keyPos.x, keyPos.y + keyH * 0.5 + 0.4 + 0.15 * sin(keySpin * PI / 90.0), keyPos.z);    //floats and bobs
    glRotatef(keySpin, 0, 1, 0);
    glScalef(keyH / tallest, keyH / tallest, keyH / tallest);
    glTranslatef(-mid.x, -mid.y, -mid.z);   //center the model on the point

    glColor3f(1.0, 1.0, 1.0);
    glEnable(GL_ALPHA_TEST);    //pixel-art texture: drop see-through pixels
    glAlphaFunc(GL_GREATER, 0.5f);

    glMatrixMode(GL_TEXTURE);   //FBX puts v = 0 at the bottom of the image, SOIL at the top: flip v
    glPushMatrix();
    glLoadIdentity();
    glScalef(1.0f, -1.0f, 1.0f);    //v -> -v, same as 1 - v with GL_REPEAT
    glMatrixMode(GL_MODELVIEW);

    keyMdl->recursive_render(keyMdl->scene, keyMdl->scene->mRootNode);

    glMatrixMode(GL_TEXTURE);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);

    glDisable(GL_ALPHA_TEST);
    glPopMatrix();
}

void _Scene::pressBtn() {
    if (tpTimer > 0) return;    //already teleporting
    if (!myLvl->onExit(myCam->eye.x, myCam->eye.z)) return;
    if (!myLvl->facingBtn(myCam->eye, myCam->des)) return;
    if (!hasKey) {      //locked: Doom's "oof" when using a door without the key
        mySnd->playSnd("sound/player umf.wav");
        return;
    }

    tpTimer = tpDelay;
    myLvl->tpCharge = 0.001;    //exit tile starts pulsing
    mySnd->playSnd("sound/switch on.wav");
}

bool _Scene::updateTeleport() {
    if (tpTimer <= 0) return false;

    if (!myLvl->onExit(myCam->eye.x, myCam->eye.z)) {  //stepped off: cancel
        tpTimer = 0;
        myLvl->tpCharge = 0;
        stopTpSnd(true);
        return false;
    }

    tpTimer -= _Scene::deltaT;
    myLvl->tpCharge = 1.0 - tpTimer / tpDelay;
    if (!tpSnd && tpTimer <= tpSndLead) tpSnd = mySnd->playSndTracked("sound/teleport.wav");   //ends as the level changes
    if (tpTimer > 0) return false;

    stopTpSnd(false);   //let the last bit of the sound play over the stage clear screen
    stateMngr->currentState = STAGE_CLEAR;  //next level loads when the player leaves this screen (WndMsg)
    while (ShowCursor(TRUE) < 0);   //state changed outside WndMsg, so show the pointer here
    for (int i = 0; i < 256; i++) myKbMs->keyHeld[i] = false;
    return true;
}

void _Scene::stopTpSnd(bool cut) {
    if (!tpSnd) return;
    if (cut) tpSnd->stop();
    tpSnd->drop();
    tpSnd = nullptr;
}

void _Scene::playDieSnd() {
    int n = rand() % numDieSnds;
    if (n == lastDieSnd) n = (n + 1 + rand() % (numDieSnds - 1)) % numDieSnds;   //never the same one twice in a row
    lastDieSnd = n;
    mySnd->playSnd(dieSnd[n]);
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

    string title = "Doom and Gloom | Level " + to_string(myLvl->lvlNum + 1) +
        " | Health: " + to_string(myPly->health) +
        " | " + myWpn[curWpn]->name +
        " " + to_string(myWpn[curWpn]->mag) + " / " +
        (myWpn[curWpn]->infiniteReserve ? string("inf") : to_string(myWpn[curWpn]->reserve)) +
        (myWpn[curWpn]->reloading ? " (reloading)" : "") +
        " | Kills " + to_string(score);

    if (hasKey) title += " | Keycard: go to the exit";
    else if (keySpawned) title += " | Keycard dropped";
    else title += " | Enemies left " + to_string(enemiesLeft());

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
            if (prevState == PLAYING && wParam >= '1' && wParam < '1' + numLvls) loadLevel(wParam - '1');   //level select (debug)
            if (prevState == PLAYING && wParam == 'F' && !(lParam & 0x40000000)) pressBtn();   //exit button
            if (prevState == PLAYING && wParam == 'Q' && !(lParam & 0x40000000)) nextWpn();   //switch weapon
            if (prevState == PLAYING && wParam == 'R' && !(lParam & 0x40000000)) reloadWpn();     //reload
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

    // entering or leaving the game
    GameState newState = stateMngr->currentState;

    if (newState != prevState) {

        if (newState == PLAYING) {

            if (prevState == MAIN_MENU) {
                newGame();
            }

            else if (prevState == STAGE_CLEAR) {

                if (myLvl->lvlNum < numLvls - 1) {
                    loadLevel(myLvl->lvlNum + 1);
                    mySnd->playSnd("sound/teleport.wav");
                }
                else {
                    // Completed the final level
                    stateMngr->currentState = GAME_WIN;
                }
            }

            else if (prevState == GAME_OVER) {

                // Restart the level where the player died
                myPly->health = 100;
                myPly->isLive = true;
                myPly->hurtTimer = 0;

                loadLevel(myLvl->lvlNum);
            }

            if (stateMngr->currentState == PLAYING) {
                centerCursor(hWnd);
                mseSettling = true;
                while (ShowCursor(FALSE) >= 0);
            }
        }

        else if (prevState == PLAYING) {
            while (ShowCursor(TRUE) < 0);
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
