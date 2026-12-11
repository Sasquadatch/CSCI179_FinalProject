#include "_enemyFast.h"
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
static const float roarGap = 1.5f;	//seconds between roars while it keeps attacking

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
	float dx = playerPos.x - pos.x;
	float dz = playerPos.z - pos.z;

	float distance = sqrt(dx * dx + dz * dz);

	float stopDistance = attackDistance;

	yaw = atan2(-dz, dx) * 180.0f / PI;

	if (painTimer > 0)
		painTimer -= deltaT;

	attacking = (distance <= stopDistance);

	if (attacking)
		attackTime += deltaT;
	else
		attackTime = 0;

	if (distance > stopDistance && distance > 0.001f)
	{
		float dirX = dx / distance;
		float dirZ = dz / distance;

		// Always move at least as fast as the fast enemy's base speed
		float speed = (fastSpeed > moveSpeed) ? fastSpeed : moveSpeed;

		pos.x += dirX * speed * deltaT;
		pos.z += dirZ * speed * deltaT;

		actionTrigger = (dx < 0) ? RUNL : RUNR;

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
		attackSndTimer -= deltaT;
		if (!wasAttacking || attackSndTimer <= 0) {	//attack starts, or keeps going
			sndOut = pickSnd(mancAtk, numMancAtk, lastAtkSnd);
			sndIdle = false;
			attackSndTimer = roarGap;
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
	wasAttacking = attack;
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
	wasAttacking = false;
	attackSndTimer = 0;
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
			body.display(deltaT);

			// Hold the final death frame
			if (body.isFinished()) {
				body.setFrame(20);
			}
		}

		else {
			body.setTexture(skin.tex);

			if (painTimer > 0) {
				// Pain animation: frames 11-13
				body.setRange(11, 13, false, 12);
			}
			else if (attacking) {
				// Attack animation: frames 6-10
				body.setRange(6, 10, true, 8);
			}
			else if (fabs(pos.x) >= 0) {
				// Walking animation: frames 2-5
				body.setRange(2, 5, true, 8);
			}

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

	if (health <= 0) {
		active = false;
		dying = true;

		// Start death animation ONCE
		body.setTexture(deathSkin.tex);
		body.setRange(14, 20, false, 8);
	}
	else {
		painTimer = 0.25f;
	}
}

void _enemyFast::initModel(const char* dir)
{
	std::string d(dir);

	// Load Imp textures
	skin.loadTex((d + "imp.png").c_str());
	deathSkin.loadTex((d + "imp3.png").c_str());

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
	wasPain = false;

	if (use3D) {
		body.setTexture(skin.tex);
		body.setRange(0, 1, true, 3);
	}
}