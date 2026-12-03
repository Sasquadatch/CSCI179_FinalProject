#include "_enemySlow.h"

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
	// Calculate direction toward player
	float dx = playerPos.x - pos.x;
	float dz = playerPos.z - pos.z;

	// Calculate distance on the ground (XZ plane)
	float distance = sqrt(dx * dx + dz * dz);

	// Distance at which the enemy stops
	float stopDistance = 2.5f;

	if (distance > stopDistance) {

		float dirX = dx / distance;
		float dirZ = dz / distance;

		pos.x += dirX * bulkySpeed * deltaT;
		pos.z += dirZ * bulkySpeed * deltaT;

		actionTrigger = (dx < 0) ? RUNL : RUNR;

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

}

void _enemySlow::drawEnms(float)
{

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

void _enemySlow::takeHit()
{
	if (!active)
		return;

	health--;

	if (health <= 0) {
		active = false;
		respawnTimer = 2.0f;

	}
}
