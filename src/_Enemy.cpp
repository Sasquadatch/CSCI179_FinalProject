#include "_Enemy.h"
#include "_Sounds.h"

#define numDemonIdle 4
#define numDemonAtk 4
static const char* demonIdle[numDemonIdle] = {
    "sound/demon idle 1.ogg", "sound/demon idle 2.ogg", "sound/demon idle 3.ogg", "sound/demon idle 4.ogg"
};
static const char* demonAtk[numDemonAtk] = {
    "sound/demon attack 1.ogg", "sound/demon attack 2.ogg", "sound/demon attack 3.ogg", "sound/demon attack 4.ogg"
};
static const float idleMin = 4.0f, idleMax = 10.0f;	//seconds between growls

_Enemy::_Enemy() {
	pos.x = 0;
	pos.y = -2;
	pos.z = -5;

	siz.x = siz.y = siz.z = 1;

}

_Enemy::~_Enemy() {

}

void _Enemy::initEnms(const char* idle, const char* walk1, const char* walk2) {
	myTex[0].loadTex(idle);
	myTex[1].loadTex(walk1);
	myTex[2].loadTex(walk2);
}

void _Enemy::update(float deltaT, vec3& playerPos, vec3& lookAt, float enemySpeed) {

    moveSpeed = enemySpeed;
    landedHit = false;

    // Distance at which the enemy stops: close enough to bite, a little further once it's biting
    // (so backing off a touch doesn't restart the bite before it lands)
    float stopDistance = wasBiting ? attackRange + attackSlack : attackRange;

    //the brain decides where to go and whether it is in reach (it still watches while flinching)
    bool flinching = inPain && !Enms[PAIN].isFinished();
    ai.think(deltaT, pos, moveSpeed, stopDistance, flinching);
    yaw = ai.yawDeg;

    if (ai.justSpotted) {	//sight growl
        sndOut = pickSnd(demonIdle, numDemonIdle, lastIdleSnd);
        sndIdle = false;
        idleSndTimer = randSec(idleMin, idleMax);
    }

    if (inPain) {	//flinch in place until the pain animation is back where it started
        if (flinching) { wasBiting = false; return; }
        inPain = false;
        int next = ai.wantAttack ? (use3D ? ATTACK : IDLE) : (ai.moving ? RUNR : IDLE);
        Enms[next].blendFrom(Enms[PAIN], 0.08f);	//ease out of the pain pose
        setState(next);
    }

    if (!ai.wantAttack) {
        pos.x += ai.move.x;
        pos.z += ai.move.z;
        wasBiting = false;

        if (ai.moving) {
            if (actionTrigger != RUNR && use3D) Enms[RUNR].blendFrom(Enms[actionTrigger], 0.1f);
            setState(RUNR);

            // Animate walking (sprite)
            animTimer += deltaT;
            if (animTimer >= animSpeed) {
                animTimer = 0;
                currentFrame = (currentFrame == 1) ? 2 : 1;
            }
        }
        else {
            if (actionTrigger != IDLE && use3D) Enms[IDLE].blendFrom(Enms[actionTrigger], 0.15f);
            setState(IDLE);
            currentFrame = 0;
            animTimer = 0;
        }
    }
    else {
        pos.x += ai.move.x;	//small drift apart from other attackers
        pos.z += ai.move.z;
        currentFrame = 0;
        animTimer = 0;

        //bite clock: one bite animation, then a rest in the idle pose, then the next bite
        if (!wasBiting) biteClock = 0;
        float prev = biteClock;
        biteClock += deltaT;
        float hitAt = biteHitFrame / biteFps;
        float period = biteFrames / biteFps;
        if (prev < hitAt && biteClock >= hitAt) landedHit = true;
        if (biteClock >= period + biteRest) biteClock -= period + biteRest;	//next bite

        //ATTACK restarts from its first frame each time it's entered, so it stays in step with the clock
        int want = (use3D && biteClock < period) ? ATTACK : IDLE;
        if (want != actionTrigger && use3D) Enms[want].blendFrom(Enms[actionTrigger], 0.1f);	//ease between bite and rest
        setState(want);
        wasBiting = true;
    }

    updateSounds(deltaT, ai.wantAttack);
}

void _Enemy::updateSounds(float deltaT, bool attacking) {
    if (attacking) {
        if (landedHit) {	//with the bite: the jaws close on the same frame as the damage
            sndOut = pickSnd(demonAtk, numDemonAtk, lastAtkSnd);
            sndIdle = false;
            idleSndTimer = randSec(idleMin, idleMax);	//no growl right after a bite
        }
    }
    else {
        idleSndTimer -= deltaT;
        if (idleSndTimer <= 0) {
            sndOut = pickSnd(demonIdle, numDemonIdle, lastIdleSnd);
            sndIdle = true;
            idleSndTimer = randSec(idleMin, idleMax);
        }
    }
}

const char* _Enemy::takeSound(bool& idle) {
    const char* s = sndOut;
    idle = sndIdle;
    sndOut = nullptr;
    return s;
}

void _Enemy::resetSounds() {
    sndOut = nullptr;
    idleSndTimer = randSec(idleMin, idleMax);	//spread out: a level doesn't start with every enemy growling
}

void _Enemy::drawEnms(float deltaT) {

    if (use3D) {
        if (!active && !dying) return;

        glPushMatrix();
        glTranslatef(pos.x, pos.y, pos.z);
        glRotatef(yaw, 0, 1, 0);
        glScalef(siz.x, siz.y, siz.z);
        glColor4f(1, 1, 1, 1);	//GL_COLOR_MATERIAL is on: a leftover color would tint the model
        Enms[actionTrigger].display(deltaT);
        glPopMatrix();
        return;
    }
    
    if (!active)
        return;

    glPushAttrib(GL_ENABLE_BIT | GL_COLOR_BUFFER_BIT |
        GL_TEXTURE_BIT | GL_CURRENT_BIT |
        GL_DEPTH_BUFFER_BIT);

    glPushMatrix();

    glTranslatef(pos.x, pos.y, pos.z);

    GLfloat modelview[16];
    GLfloat billboard[16];

    glGetFloatv(GL_MODELVIEW_MATRIX, modelview);

    billboard[0] = modelview[0];
    billboard[1] = modelview[4];
    billboard[2] = modelview[8];
    billboard[3] = 0;

    billboard[4] = modelview[1];
    billboard[5] = modelview[5];
    billboard[6] = modelview[9];
    billboard[7] = 0;

    billboard[8] = modelview[2];
    billboard[9] = modelview[6];
    billboard[10] = modelview[10];
    billboard[11] = 0;

    billboard[12] = 0;
    billboard[13] = 0;
    billboard[14] = 0;
    billboard[15] = 1;

    glMultMatrixf(billboard);

    glScalef(siz.x, siz.y, siz.z);

    myTex[currentFrame].texBind();

    glDisable(GL_LIGHTING);
    glEnable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);

    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // Discard see-through pixels so they don't write depth and hide sprites drawn behind them later
    glEnable(GL_ALPHA_TEST);
    glAlphaFunc(GL_GREATER, 0.5f);

    glColor4f(1, 1, 1, 1);

    glBegin(GL_QUADS);

    glTexCoord2f(0, 1);
    glVertex3f(-0.5f, 0.0f, 0);

    glTexCoord2f(1, 1);
    glVertex3f(0.5f, 0.0f, 0);

    glTexCoord2f(1, 0);
    glVertex3f(0.5f, 1.0f, 0);

    glTexCoord2f(0, 0);
    glVertex3f(-0.5f, 1.0f, 0);

    glEnd();

    glPopMatrix();
    glPopAttrib();
}

void _Enemy::initModel(const char* mdl, const char* skin, const char* dieMdl, const char* dieSkin) {
    //living model: one file shared by the IDLE, RUNL, RUNR and ATTACK slots (parsed once for every enemy)
    myTex[IDLE].loadTex(skin);
    Enms[IDLE].modelInit(mdl, myTex[IDLE].tex);
    for (int s = RUNL; s <= ATTACK; s++) Enms[s].modelInit(Enms[IDLE]);
    Enms[PAIN].modelInit(Enms[IDLE]);

    //frame names from Monsters/Demon_Pinky/ANIMATIONS.txt
    Enms[IDLE].setSequence("idle", true, 4);	//frames 0-1
    Enms[RUNL].setSequence("run", true, 12);	//frames 2-11
    Enms[RUNR].setSequence("run", true, 12);
    Enms[ATTACK].setSequence("bite", true, biteFps);	//frames 14-18
    Enms[PAIN].setSequence("pain", false, 8, true);	//frames 12-13-12: plays forward then back
    for (int s = IDLE; s <= ATTACK; s++) Enms[s].setHeight(1.0f);	//1 unit tall, siz scales it
    Enms[PAIN].setHeight(1.0f);

    //death: its own file and skin, plays once and holds the last frame
    myTex[DIE].loadTex(dieSkin);
    Enms[DIE].modelInit(dieMdl, myTex[DIE].tex);
    Enms[DIE].setRange(0, Enms[DIE].frameCount() - 1, false, 10);
    float h = Enms[IDLE].modelHeight();
    if (h > 0) Enms[DIE].setScale(1.0f / h);	//same scale as the living model (the death pose is lower)

    use3D = true;
}

void _Enemy::setState(int s) {
    if (s == actionTrigger) return;
    actionTrigger = s;
    Enms[s].resetAnim();
}

bool _Enemy::takeHit(int dmg) {
    if (!active) return false;

    health -= dmg;
    ai.onHurt();	//knows where the shot came from
    if (health <= 0) {
        kill();
        return true;
    }

    if (!use3D) return false;	//sprites have no pain animation
    Enms[PAIN].blendFrom(Enms[actionTrigger], 0.08f);	//ease into the pain pose (from itself when hit again mid-flinch)
    inPain = true;
    if (actionTrigger == PAIN) Enms[PAIN].resetAnim();	//hit again: restart the flinch
    else setState(PAIN);
    return false;
}

void _Enemy::kill() {
    inPain = false;
    active = false;
    dying = true;
    setState(DIE);
}
