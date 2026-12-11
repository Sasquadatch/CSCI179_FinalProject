#include "_Scene.h"
#include <string>

auto lTime = chrono::steady_clock::now();   //init time

const char* dieSnd[numDieSnds] = {    //demon death sounds (the mod's DemonDie set), one is picked at random
    "sound/demon death 1.ogg",
    "sound/demon death 2.ogg",
    "sound/demon death 3.ogg",
    "sound/demon death 4.ogg",
    "sound/demon death 5.ogg"
};

const char* mancDieSnd[numMancDieSnds] = {    //Mancubus death sounds, one is picked at random
    "sound/mancubus death 1.ogg",
    "sound/mancubus death 2.ogg",
    "sound/mancubus death 3.ogg"
};

const char* impDieSnd[numImpDieSnds] = {    //Imp death sounds, one is picked at random
    "sound/imp death 1.ogg",
    "sound/imp death 2.ogg",
    "sound/imp death 3.ogg",
    "sound/imp death 4.ogg"
};

    _Scene::_Scene(){   //constructor
        mse.x = mse.y = mse.z = 0;
        mseCenter.x = mseCenter.y = 0;

        for (int i = 0; i < numObjTypes; i++) objMdls[i] = new _ModelLoader();
        for (int i = 0; i < numWpn; i++) myWpn[i] = new _Weapon();
        wpnPos.x = wpnPos.y = wpnPos.z = 0;

        myWpn[PISTOL]->setupPistol();      //stats and model files live in _Weapon
        myWpn[SHOTGUN]->setupShotgun();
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
    for (int i = 0; i < numWpn; i++) myWpn[i]->loadModels();
    wpnPickTex.loadTex("mdl/Shotgun/Gshotgun.png");
    wpnPickMdl.modelInit("mdl/Shotgun/Gshotgun.md2", wpnPickTex.tex);
    ammoTex.loadTex("mdl/Ammo/Shellbox.png");
    ammoMdl.modelInit("mdl/Ammo/Shellbox.md2", ammoTex.tex);    //origin on the floor
    ammoMdl.setScale(ammoScale);
    stimTex.loadTex("mdl/Health/Stim.png");
    stimMdl.modelInit("mdl/Health/Stim.md2", stimTex.tex);    //origin on the floor
    stimMdl.setScale(stimScale);
    kitTex.loadTex("mdl/Health/Kit.png");
    kitMdl.modelInit("mdl/Health/Kit.md2", kitTex.tex);
    kitMdl.setScale(kitScale);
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

        //Demon: aggressive charger
        _EnemyAI& ai = myEnms[i].ai;
        ai.bodyRad = myEnms[i].bodyRad;
        ai.wallRad = 0.5f;
        ai.flankAmt = 0.5f;
        ai.charger = true;
        ai.turnRate = 8.0f;
        ai.memory = 0.75f;
    }

    for (int i = 0; i < numEnemySlow; i++) {
        myEnmsSlow[i].initModel("mdl/Mancubus/");

        myEnmsSlow[i].active = true;

        myEnmsSlow[i].siz.x = 2.25f;    //24 of 32 drawn rows: keeps the pixels square at 3 high
        myEnmsSlow[i].siz.y = 3.0f;
        myEnmsSlow[i].siz.z = 1.0f;

        //Mancubus: slow tank, comes straight on and holds its ground while it waits
        _EnemyAI& ai = myEnmsSlow[i].ai;
        ai.bodyRad = myEnmsSlow[i].bodyRad;
        ai.wallRad = myEnmsSlow[i].wallRad;
        ai.flankAmt = 0.15f;
        ai.sepExtra = 1.2f;
        ai.slotWeight = 2;
        ai.ringStrafe = false;
        ai.ringDist = 5.0f;
        ai.turnRate = 3.5f;
        ai.memory = 2.0f;
    }

    // Initialize Fast Enemies (Imp)
    for (int i = 0; i < numEnemyFast; i++) {
        myEnmsFast[i].mdlHeight = 2.8f;    //upright, so taller than the hunched Demon (2.0), shorter than the Mancubus (3.0)
        myEnmsFast[i].initModel("mdl/Imp/");

        myEnmsFast[i].hitRad = 0.45f;
        myEnmsFast[i].hitH = 2.8f;    //matches mdlHeight
        myEnmsFast[i].wallRad = 0.4f;
        myEnmsFast[i].bodyRad = 0.4f;

        myEnmsFast[i].moveSpeed = 6.0f;

        myEnmsFast[i].attackDamage = 25;

        //Imp: fast flanker, weaves in, claws, backs off
        _EnemyAI& ai = myEnmsFast[i].ai;
        ai.bodyRad = myEnmsFast[i].bodyRad;
        ai.wallRad = myEnmsFast[i].wallRad;
        ai.flankAmt = 1.0f;
        ai.weaveAmt = 0.6f;
        ai.hitAndRun = true;
        ai.turnRate = 10.0f;
        ai.memory = 0.75f;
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

    if ((stateMngr->currentState == PLAYING || stateMngr->currentState == POPUP_MENU) && !myPly->isLive)
        drawDeathFade();    //under the HUD and the pause menu

    stateMngr->drawState();     //menu on top of the world

    if (stateMngr->currentState == PLAYING || stateMngr->currentState == POPUP_MENU) {
        _Weapon* w = myWpn[curWpn];
        stateMngr->drawHUD(myPly->health, w->mag, w->reserve, w->infiniteReserve);  //numbers on the HUD bar
    }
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
    hpCount = 0;
    slowCount = 0;
    fastCount = 0;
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
            case 'h': case 'm':     //health: stimpack or medikit
                if (hpCount >= numHealthPck) {
                    cout << "Level " << n + 1 << ": more 'h'/'m' cells than numHealthPck (" << numHealthPck << "), extra ignored" << endl;
                    break;
                }
                hpPos[hpCount] = myLvl->cellPos(c, r);
                hpPos[hpCount].y = groundY;
                hpLive[hpCount] = true;
                hpKit[hpCount] = (myLvl->map[r][c] == 'm');
                hpCount++;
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

            case 'f':   // fast enemy
                if (fastCount >= numEnemyFast) {
                    cout << "Level " << n + 1
                        << ": more 'f' cells than numEnemyFast ("
                        << numEnemyFast << "), extra ignored" << endl;
                    break;
                }

                fastHome[fastCount] = myLvl->cellPos(c, r);
                fastHome[fastCount].y = groundY;
                fastCount++;
                break;
            }
        }
    }

    for (int i = 0; i < numEnms; i++) {    //enemies without a spawn cell stay off
        myEnms[i].active = (i < enmCount);
        if (i < enmCount) myEnms[i].pos = enmHome[i];
        myEnms[i].dying = false;    //no corpses carried into the next level
        myEnms[i].inPain = false;
        myEnms[i].health = myEnms[i].maxHealth;
        myEnms[i].setState(_Enemy::RUNL);
        myEnms[i].currentFrame = 1;
        myEnms[i].animTimer = 0;
        myEnms[i].respawnTimer = 0.0f;
        myEnms[i].resetSounds();
        myEnms[i].ai.reset(myEnms[i].pos);   //idle at its spawn, unaware of the player
    }

    for (int i = 0; i < numEnemySlow; i++) {    //slow enemies without a spawn cell stay off
        myEnmsSlow[i].active = (i < slowCount);
        if (i < slowCount) myEnmsSlow[i].pos = slowHome[i];
        myEnmsSlow[i].health = myEnmsSlow[i].maxHealth;
        myEnmsSlow[i].respawnTimer = 0;
        myEnmsSlow[i].currentFrame = 0;
        myEnmsSlow[i].resetModel();    //alive again: no corpse, walking
        myEnmsSlow[i].resetSounds();
        myEnmsSlow[i].ai.reset(myEnmsSlow[i].pos);
    }

    // Reset fast enemies
    for (int i = 0; i < numEnemyFast; i++) {
        myEnmsFast[i].active = (i < fastCount);

        if (i < fastCount)
            myEnmsFast[i].pos = fastHome[i];

        myEnmsFast[i].health = myEnmsFast[i].maxHealth;
        myEnmsFast[i].respawnTimer = 0;
        myEnmsFast[i].currentFrame = 0;

        myEnmsFast[i].resetModel();
        myEnmsFast[i].resetSounds();
        myEnmsFast[i].ai.reset(myEnmsFast[i].pos);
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
    myWpn[SHOTGUN]->clearAmmo();   //no shells until the shotgun or a box is picked up
    curWpn = PISTOL;

    loadLevel(0);   //also reloads the pistol, resets fire delay, bullets and places the pickups
}

void _Scene::updateGame() {
    if (!myPly->isLive) {   //dying: no control, the death animation plays out
        updateDeath();
        return;
    }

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

                    // Bullet disappears
                    myBlt[i].isLive = false;
                    myBlt[i].actionTrigger = myBlt[i].HIT;

                    // Flinches until its health runs out, then dead (dead for the rest of the level)
                    if (myEnms[j].takeHit(myBlt[i].damage)) {
                        lastKill = myEnms[j].pos;
                        playDieSnd();   //one of the demon death sounds

                        score++;
                        showScore();
                    }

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

                    // Remove the bullet's damage
                    myEnmsSlow[j].takeHit(myBlt[i].damage);

                    // Bullet disappears
                    myBlt[i].isLive = false;
                    myBlt[i].actionTrigger = myBlt[i].HIT;

                    // Only award score when bulky enemy dies
                    if (!myEnmsSlow[j].active) {
                        lastKill = myEnmsSlow[j].pos;
                        mySnd->playSnd(pickSnd(mancDieSnd, numMancDieSnds, lastMancDieSnd));

                        score++;
                        showScore();
                    }

                    break;
                }
            }

            if (!myBlt[i].isLive) break;

            // Fast enemy hits
            for (int j = 0; j < numEnemyFast; j++) {

                if (!myEnmsFast[j].active) continue;

                float dx = myBlt[i].pos.x - myEnmsFast[j].pos.x;
                float dz = myBlt[i].pos.z - myEnmsFast[j].pos.z;

                float r = myEnmsFast[j].hitRad + myBlt[i].radius;
                float h = myBlt[i].pos.y - myEnmsFast[j].pos.y;

                if (dx * dx + dz * dz < r * r &&
                    h >= 0 && h <= myEnmsFast[j].hitH) {

                    myEnmsFast[j].takeHit(myBlt[i].damage);

                    myBlt[i].isLive = false;
                    myBlt[i].actionTrigger = myBlt[i].HIT;

                    // Award score when fast enemy dies
                    if (!myEnmsFast[j].active) {
                        lastKill = myEnmsFast[j].pos;

                        mySnd->playSnd(pickSnd(impDieSnd, numImpDieSnds, lastImpDieSnd));

                        score++;
                        showScore();
                    }

                    break;
                }
            }

            if (!myBlt[i].isLive) break;
        }
    }

    float enemySpeed = 3.0f + (score * 0.2f);

    if (enemySpeed > 10.0f)
        enemySpeed = 10.0f;

    if (idleSndWait > 0) idleSndWait -= deltaT;

    //enemy brains: share the player and every live enemy, hear gunshots, hand out attacker slots
    _EnemyAI::beginFrame(myLvl, myCam->eye, myPly->isLive, deltaT);
    for (int i = 0; i < enmCount; i++) if (myEnms[i].active) _EnemyAI::add(&myEnms[i].ai, myEnms[i].pos);
    for (int i = 0; i < slowCount; i++) if (myEnmsSlow[i].active) _EnemyAI::add(&myEnmsSlow[i].ai, myEnmsSlow[i].pos);
    for (int i = 0; i < fastCount; i++) if (myEnmsFast[i].active) _EnemyAI::add(&myEnmsFast[i].ai, myEnmsFast[i].pos);
    _EnemyAI::endRegister();

    // Move enemies (a dead enemy stays dead: each level has a fixed set)
    for (int i = 0; i < enmCount; i++) {   //only enemies the level placed

        // Move enemy toward player
        if (myEnms[i].active) {
            float ox = myEnms[i].pos.x;
            float oz = myEnms[i].pos.z;
            myEnms[i].update(deltaT, myCam->eye, myCam->des, enemySpeed);
            bool idle;
            if (const char* snd = myEnms[i].takeSound(idle)) playEnemySnd(snd, idle, myEnms[i].pos);
            float nx = myEnms[i].pos.x;
            float nz = myEnms[i].pos.z;

            myEnms[i].pos.x = ox;   //same wall slide as the player
            myEnms[i].pos.z = oz;
            if (!myLvl->isBlocked(nx, oz, 0.5f)) myEnms[i].pos.x = nx;
            if (!myLvl->isBlocked(myEnms[i].pos.x, nz, 0.5f)) myEnms[i].pos.z = nz;
        }
    }

    // Regular enemy bite damage: once per bite animation, when the jaws close
    for (int i = 0; i < enmCount; i++) {

        if (!myEnms[i].active || !myEnms[i].landedHit) continue;

        float dx = myCam->eye.x - myEnms[i].pos.x;
        float dz = myCam->eye.z - myEnms[i].pos.z;

        float distance = sqrt(dx * dx + dz * dz);

        if (distance <= myEnms[i].attackRange + myEnms[i].attackSlack && myPly->isLive) {  //same reach it bites from
            hurtPlayer(10);  // 10 damage per hit
        }
    }

    float bulkySpeed = 1.5f;

    for (int i = 0; i < slowCount; i++) {

        if (myEnmsSlow[i].active) {
            float ox = myEnmsSlow[i].pos.x;
            float oz = myEnmsSlow[i].pos.z;
            myEnmsSlow[i].update(deltaT, myCam->eye, myCam->des, bulkySpeed);
            bool idle;
            if (const char* snd = myEnmsSlow[i].takeSound(idle)) playEnemySnd(snd, idle, myEnmsSlow[i].pos);
            float nx = myEnmsSlow[i].pos.x;
            float nz = myEnmsSlow[i].pos.z;
            float wr = myEnmsSlow[i].wallRad;

            myEnmsSlow[i].pos.x = ox;   //same wall slide as the player
            myEnmsSlow[i].pos.z = oz;
            if (!myLvl->isBlocked(nx, oz, wr)) myEnmsSlow[i].pos.x = nx;
            if (!myLvl->isBlocked(myEnmsSlow[i].pos.x, nz, wr)) myEnmsSlow[i].pos.z = nz;
        }
    }

    // Fast enemy movement
    for (int i = 0; i < fastCount; i++) {

        if (myEnmsFast[i].active) {

            float ox = myEnmsFast[i].pos.x;
            float oz = myEnmsFast[i].pos.z;

            myEnmsFast[i].update(
                deltaT,
                myCam->eye,
                myCam->des,
                4.0f
            );

            // Play Mancubus placeholder sounds
            bool idle;

            if (const char* snd = myEnmsFast[i].takeSound(idle))
                playEnemySnd(snd, idle, myEnmsFast[i].pos);

            float nx = myEnmsFast[i].pos.x;
            float nz = myEnmsFast[i].pos.z;
            float wr = myEnmsFast[i].wallRad;

            // Wall collision and sliding
            myEnmsFast[i].pos.x = ox;
            myEnmsFast[i].pos.z = oz;

            if (!myLvl->isBlocked(nx, oz, wr))
                myEnmsFast[i].pos.x = nx;

            if (!myLvl->isBlocked(myEnmsFast[i].pos.x, nz, wr))
                myEnmsFast[i].pos.z = nz;
        }
    }

    separateBodies();   //no two enemies in the same spot, none inside the player

    // Bulky enemy attack damage: once per attack animation, when the cannons fire
    for (int i = 0; i < slowCount; i++) {

        if (!myEnmsSlow[i].active || !myEnmsSlow[i].landedHit) continue;

        float dx = myCam->eye.x - myEnmsSlow[i].pos.x;
        float dz = myCam->eye.z - myEnmsSlow[i].pos.z;

        float distance = sqrt(dx * dx + dz * dz);

        if (distance <= myEnmsSlow[i].attackRange + myEnmsSlow[i].attackSlack && myPly->isLive) {  //same reach it attacks from

            hurtPlayer(40);  // 40 damage per hit
        }
    }

    // Fast enemy claw damage: once per swing, on the frame the claw lands
    for (int i = 0; i < fastCount; i++) {

        if (!myEnmsFast[i].active || !myEnmsFast[i].landedHit) continue;

        float dx = myCam->eye.x - myEnmsFast[i].pos.x;
        float dz = myCam->eye.z - myEnmsFast[i].pos.z;

        float distance = sqrt(dx * dx + dz * dz);

        if (distance <= myEnmsFast[i].attackRange + myEnmsFast[i].attackSlack && myPly->isLive) {  //same reach it swings from
            hurtPlayer(myEnmsFast[i].attackDamage);
        }
    }

    // Check if the player has died: play the death animation before the game over screen
    if (myPly->health <= 0) {
        startDeath();
        return;
    }

    updateKey();
    updateWpnPickup();
    updateAmmoPickups();
    updateHealthPickups();

    _Weapon* w = myWpn[curWpn];
    if (w->updateWeapon(_Scene::deltaT)) showScore();     //reload, auto reload on an empty magazine
    if (const char* s = w->takeSound()) mySnd->playSnd(s);    //reload sound the weapon asked for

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
    for (int i = 0; i < numEnemyFast; i++) { myEnmsFast[i].drawEnms(deltaT); }
    drawKey();
    drawWpnPickup();
    drawAmmoPickups();
    drawHealthPickups();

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

    if (w->shoot(myCam, myBlt, numBlt) == 0) return;    //every bullet still in the air

    myPly->fireTimer = w->fireDelay;   //Doom style: one shot per fire animation
    mySnd->playSnd(w->sound);
    _EnemyAI::makeNoise(myCam->eye);   //nearby enemies come to look
    showScore();
}

void _Scene::reloadWpn() {
    _Weapon* w = myWpn[curWpn];
    if (!w->startReload()) return;     //full, already reloading, mid shot or no reserve
    if (const char* s = w->takeSound()) mySnd->playSnd(s);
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
        myWpn[SHOTGUN]->giveLoaded();    //comes loaded, plus a few boxes worth (keeps shells from earlier boxes)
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

void _Scene::updateHealthPickups() {
    if (myPly->health >= maxPlyHealth) return;     //full health: everything stays on the floor (like Doom)
    for (int i = 0; i < hpCount; i++) {
        if (!hpLive[i]) continue;
        float dx = myCam->eye.x - hpPos[i].x;
        float dz = myCam->eye.z - hpPos[i].z;
        if (dx * dx + dz * dz >= keyGrab * keyGrab) continue;

        myPly->health += hpKit[i] ? kitHeal : stimHeal;
        if (myPly->health > maxPlyHealth) myPly->health = maxPlyHealth;
        hpLive[i] = false;
        mySnd->playSnd("sound/item up.wav");
        showScore();
        if (myPly->health >= maxPlyHealth) return;     //full now: leave the rest
    }
}

void _Scene::drawHealthPickups() {
    for (int i = 0; i < hpCount; i++) {
        if (!hpLive[i]) continue;
        _Anim3D& mdl = hpKit[i] ? kitMdl : stimMdl;
        if (!mdl.md2) continue;
        glPushMatrix();
        glTranslatef(hpPos[i].x, hpPos[i].y, hpPos[i].z);    //sits on the floor
        glRotatef(keySpin, 0, 1, 0);   //turns slowly like the shell boxes
        glColor4f(1, 1, 1, 1);
        mdl.display(_Scene::deltaT);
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
        // Fast enemies separated from regular enemies
        for (int i = 0; i < fastCount; i++) {
            if (!myEnmsFast[i].active) continue;

            for (int j = 0; j < enmCount; j++) {
                if (!myEnms[j].active) continue;
                pushApart(myEnmsFast[i].pos, myEnmsFast[i].bodyRad, myEnmsFast[i].wallRad, myEnms[j].pos, myEnms[j].bodyRad, 0.5f, 0.5f );
            }

            // Separate from slow enemies
            for (int j = 0; j < slowCount; j++) {
                if (!myEnmsSlow[j].active) continue;

                pushApart(myEnmsFast[i].pos, myEnmsFast[i].bodyRad, myEnmsFast[i].wallRad, myEnmsSlow[j].pos, myEnmsSlow[j].bodyRad, myEnmsSlow[j].wallRad, 0.5f );
            }

            // Separate from other fast enemies
            for (int j = i + 1; j < fastCount; j++) {
                if (!myEnmsFast[j].active) continue;

                pushApart( myEnmsFast[i].pos,  myEnmsFast[i].bodyRad, myEnmsFast[i].wallRad, myEnmsFast[j].pos, myEnmsFast[j].bodyRad, myEnmsFast[j].wallRad, 0.5f );
            }
        }
    }

    //the player doesn't get shoved: enemies step back out of the player
    for (int i = 0; i < enmCount; i++)
        if (myEnms[i].active) pushApart(myCam->eye, myPly->radius, myPly->radius, myEnms[i].pos, myEnms[i].bodyRad, 0.5f, 0.0f);
    for (int i = 0; i < slowCount; i++)
        if (myEnmsSlow[i].active) pushApart(myCam->eye, myPly->radius, myPly->radius, myEnmsSlow[i].pos, myEnmsSlow[i].bodyRad, myEnmsSlow[i].wallRad, 0.0f);
    for (int i = 0; i < fastCount; i++)
        if (myEnmsFast[i].active)
            pushApart(myCam->eye, myPly->radius, myPly->radius,myEnmsFast[i].pos, myEnmsFast[i].bodyRad, myEnmsFast[i].wallRad,0.0f);
}

void _Scene::pushPlayerOut() {
    for (int i = 0; i < enmCount; i++)
        if (myEnms[i].active) pushApart(myCam->eye, myPly->radius, myPly->radius, myEnms[i].pos, myEnms[i].bodyRad, 0.5f, 1.0f);
    for (int i = 0; i < slowCount; i++)
        if (myEnmsSlow[i].active) pushApart(myCam->eye, myPly->radius, myPly->radius, myEnmsSlow[i].pos, myEnmsSlow[i].bodyRad, myEnmsSlow[i].wallRad, 1.0f);
    for (int i = 0; i < fastCount; i++)
        if (myEnmsFast[i].active) pushApart( myCam->eye,myPly->radius, myPly->radius, myEnmsFast[i].pos, myEnmsFast[i].bodyRad, myEnmsFast[i].wallRad, 1.0f);
}

int _Scene::enemiesLeft() {
    int n = 0;
    for (int i = 0; i < enmCount; i++) if (myEnms[i].active) n++;
    for (int i = 0; i < slowCount; i++) if (myEnmsSlow[i].active) n++;
    for (int i = 0; i < fastCount; i++) if (myEnmsFast[i].active) n++;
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

void _Scene::playEnemySnd(const char* file, bool idle, vec3& pos) {
    float dx = myCam->eye.x - pos.x;
    float dz = myCam->eye.z - pos.z;
    float dist = sqrt(dx * dx + dz * dz);
    if (dist > enemySndRange) return;   //too far away to hear

    if (idle) {     //growls take turns, attack sounds always play
        if (idleSndWait > 0) return;
        idleSndWait = idleSndGap;
    }

    float vol = 1.0f - dist / enemySndRange;
    if (vol < 0.15f) vol = 0.15f;
    mySnd->playSnd(file, vol);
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

void _Scene::hurtPlayer(int dmg) {
    myPly->hurt(dmg);
    if (myPly->isLive) mySnd->playSnd("sound/player pain.wav");    //a killing blow plays the death sound instead (startDeath)
    showScore();
}

void _Scene::startDeath() {
    mySnd->playSnd("sound/player death.wav");
    myPly->health = 0;
    myPly->isLive = false;
    myPly->deathTimer = 0;
    myPly->deathStartY = myCam->eye.y;
    myCam->velX = myCam->velZ = 0;
    _Weapon* w = myWpn[curWpn];
    w->reset();     //no reload or flash carried into the fall
    for (int i = 0; i < 256; i++) myKbMs->keyHeld[i] = false;
    showScore();
}

bool _Scene::updateDeath() {
    myPly->deathTimer += _Scene::deltaT;
    float d = myPly->deathTimer;

    //fall: fast at first, settles on the floor (ease out)
    float t = d / myPly->deathFall;
    if (t > 1) t = 1;
    float e = 1 - (1 - t) * (1 - t);

    myCam->eye.y = myPly->deathStartY + (myPly->deathEyeY - myPly->deathStartY) * e;

    //tip over sideways: roll the up vector around the view direction
    float roll = myPly->deathRoll * e * PI / 180.0;
    float yaw = myCam->rot.x * PI / 180.0;
    myCam->up.x = sin(roll) * cos(yaw);     //right vector is (cos yaw, 0, sin yaw)
    myCam->up.y = cos(roll);
    myCam->up.z = sin(roll) * sin(yaw);
    myCam->rotateXY();

    myWpn[curWpn]->lowered = e;     //gun drops out of view as the player falls

    if (d < myPly->deathTime) return false;

    //animation over: game over screen
    stateMngr->currentState = GAME_OVER;
    while (ShowCursor(TRUE) < 0);
    for (int i = 0; i < 256; i++) myKbMs->keyHeld[i] = false;
    return true;
}

void _Scene::drawDeathFade() {
    float d = myPly->deathTimer;
    float red = 0.45f * (1 - d / 0.6f);    //hit flash, gone after 0.6 s
    if (red > 0) stateMngr->drawFade(0.8f, 0.0f, 0.0f, red);

    float fadeStart = myPly->deathTime - 1.0f;     //last second goes to black
    float black = (d - fadeStart) / 1.0f;
    if (black > 0) stateMngr->drawFade(0.0f, 0.0f, 0.0f, black);
}

void _Scene::showScore() {
    if (!hWndCopy) return;

    string title = "Doom and Gloom | Level " + to_string(myLvl->lvlNum + 1) +
                   " | Health: " + to_string(myPly->health) +
                   " | " + myWpn[curWpn]->hudText() +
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
    bool canAct = (prevState == PLAYING && myPly->isLive);     //no control while the death animation plays

    switch (uMsg) {
        case WM_KEYDOWN:
            myKbMs->wparam = wParam;
            myKbMs->keyDown();
            if (canAct && wParam >= '1' && wParam < '1' + numLvls) loadLevel(wParam - '1');   //level select (debug)
            if (canAct && wParam == 'F' && !(lParam & 0x40000000)) pressBtn();   //exit button
            if (canAct && wParam == 'Q' && !(lParam & 0x40000000)) nextWpn();   //switch weapon
            if (canAct && wParam == 'R' && !(lParam & 0x40000000)) reloadWpn();     //reload
            if (!(lParam & 0x40000000))     //held key repeat must not flip the menus back and forth
                stateMngr->processInput(uMsg, wParam, mseX, mseY, dimX, dimY);
            break;
        case WM_KEYUP:
            myKbMs->wparam = wParam;
            myKbMs->keyUp();
            break;
        case WM_LBUTTONDOWN:
            stateMngr->processInput(uMsg, wParam, mseX, mseY, dimX, dimY);
            if (canAct) shoot();
            break;
        case WM_RBUTTONDOWN:
            break;
        case WM_LBUTTONUP:
        case WM_RBUTTONUP:
            break;
        case WM_MOUSEMOVE:
            if (canAct) {     //mouse look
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
