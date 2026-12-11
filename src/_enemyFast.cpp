#include "_enemyFast.h"
#include "_Sounds.h"

#define numImpIdle 3
#define numImpAtk 4
#define numImpPain 3
static const char* impIdle[numImpIdle] = {
	"sound/imp idle 1.ogg", "sound/imp idle 2.ogg", "sound/imp idle 3.ogg"
};
static const char* impAtk[numImpAtk] = {
	"sound/imp attack 1.ogg", "sound/imp attack 2.ogg", "sound/imp attack 3.ogg", "sound/imp attack 4.ogg"
};
static const char* impPain[numImpPain] = {
	"sound/imp pain 1.ogg", "sound/imp pain 2.ogg", "sound/imp pain 3.ogg"
};
static const float idleMin = 5.0f, idleMax = 12.0f;	//seconds between growls

_enemyFast::_enemyFast()
{
	pos.x = 0;
	pos.y = 0;
	pos.z = -10;

	siz.x = 1.3f;
	siz.y = 1.3f;
	siz.z = 1.0f;
}

_enemyFast::~_enemyFast()
{
}

void _enemyFast::initEnms(const char* idle, const char* walk)
{
	myTex[0].loadTex(idle);
	myTex[1].loadTex(walk);
}

void _enemyFast::update(float deltaT, vec3& playerPos,
	vec3& lookAt, float fastSpeed)
{
	// Distance at which the imp stops: close enough to claw, a little further once it's swinging
	// (so backing off a touch doesn't restart the swing before it lands)
	float stopDistance = attacking ? attackRange + attackSlack : attackRange;

	if (painTimer > 0)
		painTimer -= deltaT;

	// Always move at least as fast as the fast enemy's base speed
	float speed = (fastSpeed > moveSpeed) ? fastSpeed : moveSpeed;

	//the brain decides where to go and whether it is in reach (it still watches while flinching)
	ai.think(deltaT, pos, speed, stopDistance, painTimer > 0);
	yaw = ai.yawDeg;

	if (ai.justSpotted && painTimer <= 0) {	//sight screech
		sndOut = pickSnd(impIdle, numImpIdle, lastIdleSnd);
		sndIdle = false;
		idleSndTimer = randSec(idleMin, idleMax);
	}

	attacking = ai.wantAttack;
	landedHit = false;

	if (attacking && painTimer <= 0) {	//attack clock runs with the swing animation (pain restarts both)
		float prev = attackTime;
		attackTime += deltaT;
		float hitAt = atkHitFrame / atkFps;
		float period = atkFrames / atkFps;
		if (prev < hitAt && attackTime >= hitAt) landedHit = true;
		if (prev < period && attackTime >= period) ai.onSwingDone();	//hit and run: back off after each swing
		if (attackTime >= period + atkRest) attackTime -= period + atkRest;	//next swing after the rest
	}
	else
		attackTime = 0;

	if (painTimer > 0) {	//flinch in place
		moving = false;
		updateSounds(deltaT, attacking);
		return;
	}

	pos.x += ai.move.x;
	pos.z += ai.move.z;
	moving = ai.moving && !attacking;

	if (moving)
	{
		actionTrigger = (ai.move.x < 0) ? RUNL : RUNR;

		animTimer += deltaT;

		if (animTimer >= animSpeed)
		{
			animTimer = 0;
			currentFrame = 1;
		}
	}
	else
	{
		actionTrigger = IDLE;
		currentFrame = 0;
		animTimer = 0;
	}

	updateSounds(deltaT, attacking);
}

void _enemyFast::updateSounds(float deltaT, bool attack)
{
	if (attack) {
		if (landedHit) {	//with the swing: the claw lands on the same frame as the damage
			sndOut = pickSnd(impAtk, numImpAtk, lastAtkSnd);
			sndIdle = false;
			idleSndTimer = randSec(idleMin, idleMax);	//no growl right after an attack
		}
	}
	else if (painTimer <= 0) {	//no growling while it flinches
		idleSndTimer -= deltaT;
		if (idleSndTimer <= 0) {
			sndOut = pickSnd(impIdle, numImpIdle, lastIdleSnd);
			sndIdle = true;
			idleSndTimer = randSec(idleMin, idleMax);
		}
	}
}

const char* _enemyFast::takeSound(bool& idle)
{
	const char* s = sndOut;
	idle = sndIdle;
	sndOut = nullptr;
	return s;
}

void _enemyFast::resetSounds()
{
	sndOut = nullptr;
	idleSndTimer = randSec(idleMin, idleMax);	//spread out: a level doesn't start with every enemy groaning
}

void _enemyFast::drawEnms(float deltaT)
{

	if (use3D) {
		if (!active && !dying) return;

		glPushMatrix();

		glTranslatef(pos.x, pos.y, pos.z);
		glRotatef(yaw, 0, 1, 0);

		glColor4f(1, 1, 1, 1);

		if (dying) {
			body.display(deltaT);	//frames 14-20 once, then holds the last frame as the corpse
		}
		else {
			float period = atkFrames / atkFps;
			bool swing = attacking && painTimer <= 0 && attackTime < period;

			//pain: ease into it, then back out
			if (painTimer > 0 && !wasPain) { body.blendFrom(body, 0.06f); wasPain = true; }
			else if (painTimer <= 0 && wasPain) { body.blendFrom(body, 0.1f); wasPain = false; }

			if (painTimer > 0) {
				body.setRange(11, 13, false, 12);	//pain: frames 11-13
			}
			else if (swing) {
				if (!wasSwing) {	//new swing: start it from frame 6, in step with the attack clock
					body.blendFrom(body, 0.08f);
					body.setRange(6, 10, false, atkFps);	//attack: frames 6-10
					body.resetAnim();
				}
			}
			else if (attacking) {
				if (wasSwing) body.blendFrom(body, 0.1f);	//ease from the swing into the rest
				body.setRange(0, 1, true, 3);	//resting between swings: stand frames 0-1
			}
			else if (moving) {
				body.setRange(2, 5, true, 8);	//walk: frames 2-5
			}
			else {
				body.setRange(0, 1, true, 3);	//standing (idle, or waiting its turn): stand frames 0-1
			}
			wasSwing = swing;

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

void _enemyFast::takeHit(int dmg)
{
	if (!active)
		return;

	health -= dmg;
	ai.onHurt();	//knows where the shot came from

	if (health <= 0) {
		active = false;

		if (use3D) {	//death animation once, then the corpse stays
			dying = true;
			body.setTexture(deathSkin.tex);
			body.setRange(14, 20, false, 8);	//death: frames 14-20 (Imp3 skin, mod's MODELDEF)
			body.resetAnim();
		}
	}
	else {
		painTimer = 0.25f;	//flinch: 3 pain frames at 12 fps
		if (use3D) {
			body.setRange(11, 13, false, 12);
			body.resetAnim();	//a second hit restarts the flinch
		}
		sndOut = pickSnd(impPain, numImpPain, lastPainSnd);
		sndIdle = false;
	}
}

void _enemyFast::initModel(const char* dir)
{
	std::string d(dir);

	// Load Imp textures
	skin.loadTex((d + "Imp.png").c_str());
	deathSkin.loadTex((d + "Imp3.jpg").c_str());

	// Load the Imp model
	body.modelInit((d + "Imp.md2").c_str(), skin.tex);

	// Scale the model to the desired enemy height
	float h = body.modelHeight();
	float s = (h > 0) ? mdlHeight / h : 1.0f;

	body.setScale(s);

	// Start with the idle animation
	body.setTexture(skin.tex);
	body.setRange(0, 1, true, 3);

	use3D = true;
}

void _enemyFast::resetModel()
{
	dying = false;
	deathPart = 0;
	attacking = false;
	attackTime = 0;
	painTimer = 0;
	landedHit = false;
	wasSwing = false;
	wasPain = false;
	moving = false;

	if (use3D) {
		body.setTexture(skin.tex);
		body.setRange(0, 1, true, 3);
	}
}