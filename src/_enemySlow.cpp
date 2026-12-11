#include "_enemySlow.h"
#include "_Sounds.h"

#define numMancIdle 4
#define numMancAtk 4
static const char* mancIdle[numMancIdle] = {
    "sound/mancubus idle 1.ogg", "sound/mancubus idle 2.ogg", "sound/mancubus idle 3.ogg", "sound/mancubus idle 4.ogg"
};
static const char* mancAtk[numMancAtk] = {	//the mod has no Mancubus attack sound: its sight roar stands in
    "sound/mancubus attack 1.ogg", "sound/mancubus attack 2.ogg", "sound/mancubus attack 3.ogg", "sound/mancubus attack 4.ogg"
};
static const float idleMin = 5.0f, idleMax = 12.0f;	//seconds between groans

_enemySlow::_enemySlow()
{
    pos.x = 0;
    pos.y = 0;
    pos.z = -10;

    siz.x = 2.5f;
    siz.y = 2.5f;
    siz.z = 1.0f;
}

_enemySlow::~_enemySlow()
{
}

void _enemySlow::initEnms(const char* idle, const char* walk)
{
	myTex[0].loadTex(idle);
	myTex[1].loadTex(walk);
}

void _enemySlow::update(float deltaT, vec3& playerPos, vec3& lookAt, float bulkySpeed)
{
	// Distance at which the enemy stops: close enough to hit, a little further once it's attacking
	// (so backing off a touch doesn't restart the attack before it lands)
	float stopDistance = attacking ? attackRange + attackSlack : attackRange;

	if (painTimer > 0) painTimer -= deltaT;

	//the brain decides where to go and whether it is in reach (it still watches while flinching)
	ai.think(deltaT, pos, bulkySpeed, stopDistance, painTimer > 0);
	yaw = ai.yawDeg;

	if (ai.justSpotted) {	//sight roar
		sndOut = pickSnd(mancAtk, numMancAtk, lastAtkSnd);
		sndIdle = false;
		idleSndTimer = randSec(idleMin, idleMax);
	}

	attacking = ai.wantAttack;
	landedHit = false;
	if (attacking && painTimer <= 0) {	//attack clock runs with the attack animation (pain restarts both)
		float prev = attackTime;
		attackTime += deltaT;
		float hitAt = atkHitFrame / atkFps;
		float period = atkFrames / atkFps;
		if (prev < hitAt && attackTime >= hitAt) landedHit = true;
		if (attackTime >= period + atkRest) attackTime -= period + atkRest;	//next attack after the rest
	}
	else attackTime = 0;

	if (painTimer > 0) {	//flinch in place
		moving = false;
		updateSounds(deltaT, attacking);
		return;
	}

	pos.x += ai.move.x;
	pos.z += ai.move.z;
	moving = ai.moving && !attacking;

	if (moving) {
		actionTrigger = (ai.move.x < 0) ? RUNL : RUNR;

		// Walking animation
		animTimer += deltaT;

		if (animTimer >= animSpeed) {
			animTimer = 0;
			currentFrame = 1;
		}
	}
	else {
		actionTrigger = IDLE;
		currentFrame = 0;
		animTimer = 0;
	}

	updateSounds(deltaT, attacking);
}

void _enemySlow::updateSounds(float deltaT, bool attack)
{
	if (attack) {
		if (landedHit) {	//with the attack: the cannons fire on the same frame as the damage
			sndOut = pickSnd(mancAtk, numMancAtk, lastAtkSnd);
			sndIdle = false;
			idleSndTimer = randSec(idleMin, idleMax);	//no groan right after a roar
		}
	}
	else if (painTimer <= 0) {	//no groaning while it flinches
		idleSndTimer -= deltaT;
		if (idleSndTimer <= 0) {
			sndOut = pickSnd(mancIdle, numMancIdle, lastIdleSnd);
			sndIdle = true;
			idleSndTimer = randSec(idleMin, idleMax);
		}
	}
}

const char* _enemySlow::takeSound(bool& idle)
{
	const char* s = sndOut;
	idle = sndIdle;
	sndOut = nullptr;
	return s;
}

void _enemySlow::resetSounds()
{
	sndOut = nullptr;
	idleSndTimer = randSec(idleMin, idleMax);	//spread out: a level doesn't start with every enemy groaning
}

void _enemySlow::drawEnms(float deltaT)
{

    if (use3D) {
        if (!active && !dying) return;

        glPushMatrix();
        glTranslatef(pos.x, pos.y, pos.z);
        glRotatef(yaw, 0, 1, 0);
        glColor4f(1, 1, 1, 1);	//GL_COLOR_MATERIAL is on: a leftover color would tint the model

        if (dying) {	//part 1 plays once, then part 2 plays once and holds as the corpse
            if (deathPart == 1) {
                die1.display(deltaT);
                die1Guns.display(deltaT);
                if (die1.isFinished()) {
                    deathPart = 2;
                    die2.resetAnim();
                }
            }
            else {
                die2.display(deltaT);
                die2Guns.display(deltaT);
            }
        }
        else {
            //pain is one frame (9): ease into it, hold, then ease back out
            if (painTimer > 0 && !wasPain) { body.blendFrom(body, 0.08f); wasPain = true; }
            else if (painTimer <= 0 && wasPain) { body.blendFrom(body, 0.12f); wasPain = false; }

            if (painTimer > 0) body.setFrame(9);	//pain
            else if (attacking && attackTime < atkFrames / atkFps) body.setSequence("attack", true, atkFps);	//frames 6-8
            else if (attacking) body.setFrame(6);	//resting between attacks: hold the wind-up pose (the loop ends on it)
            else if (moving) body.setSequence("walk", true, 6);	//frames 0-5
            else body.setFrame(0);	//standing (idle, or holding its ground): first walk frame

            //attack: frames 7 and 8 use the glowing skins (the setRange calls above only restart on a change)
            int f = attacking && painTimer <= 0 && attackTime < atkFrames / atkFps ? (int)(attackTime * atkFps) % atkFrames : 0;
            body.setTexture(f == 1 ? fireSkin.tex : f == 2 ? fireSkin2.tex : skin.tex);
            body.display(deltaT);
        }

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

    // Vertically flipped texture coordinates, bottom stops at texV (no empty rows under the feet)
    glTexCoord2f(0, texV);
    glVertex3f(-0.5f, 0, 0);

    glTexCoord2f(1, texV);
    glVertex3f(0.5f, 0, 0);

    glTexCoord2f(1, 0);
    glVertex3f(0.5f, 1, 0);

    glTexCoord2f(0, 0);
    glVertex3f(-0.5f, 1, 0);

    glEnd();

    glPopMatrix();
    glPopAttrib();
}

void _enemySlow::takeHit(int dmg)
{
	if (!active)
		return;

	health -= dmg;
	ai.onHurt();	//knows where the shot came from

	if (health <= 0) {
		active = false;
		respawnTimer = 2.0f;

		if (use3D) {	//death animation, then the corpse stays
			dying = true;
			deathPart = 1;
			die1.resetAnim();
			die1Guns.resetAnim();
		}
	}
	else painTimer = 0.25f;	//flinch
}

void _enemySlow::initModel(const char* dir)
{
	std::string d(dir);
	skin.loadTex((d + "Manc.png").c_str());
	fireSkin.loadTex((d + "Mancfire.png").c_str());	//attack frames 7 and 8 glow (mod's MODELDEF)
	fireSkin2.loadTex((d + "Mancfire2.png").c_str());
	die1Skin.loadTex((d + "mancDIE0.png").c_str());
	die2Skin.loadTex((d + "mancDIE2.png").c_str());

	body.modelInit((d + "Manc.md2").c_str(), skin.tex);
	die1.modelInit((d + "Mancdeath_2.md2").c_str(), die1Skin.tex);
	die1Guns.modelInit((d + "Mancdeath_2_guns.md2").c_str(), skin.tex);	//cannons keep the normal skin
	die2.modelInit((d + "Mancdeath_4.md2").c_str(), die2Skin.tex);
	die2Guns.modelInit((d + "Mancdeath_4_guns.md2").c_str(), skin.tex);

	//every part at the same scale, so the death parts line up with the living body
	float h = body.modelHeight();
	float s = (h > 0) ? mdlHeight / h : 1.0f;
	body.setScale(s);
	die1.setScale(s); die1Guns.setScale(s);
	die2.setScale(s); die2Guns.setScale(s);

	//death frame numbers from the mod (the files' frame names aren't usable)
	die1.setRange(4, 7, false, 8);
	die1Guns.setRange(4, 7, false, 8);
	die2.setRange(0, 6, false, 8);
	die2Guns.setFrame(0);

	body.setSequence("walk", true, 6);
	use3D = true;
}

void _enemySlow::resetModel()
{
	dying = false;
	deathPart = 0;
	attacking = false;
	attackTime = 0;
	painTimer = 0;
	wasPain = false;
	moving = false;
	if (use3D) {
		body.setTexture(skin.tex);
		body.setSequence("walk", true, 6);
	}
}
