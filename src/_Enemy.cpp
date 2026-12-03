#include "_Enemy.h"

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

    // Calculate direction toward player
    float dx = playerPos.x - pos.x;
    float dz = playerPos.z - pos.z;

    // Calculate distance on the ground (XZ plane)
    float distance = sqrt(dx * dx + dz * dz);

    // Distance at which the enemy stops
    float stopDistance = 2.5f;

    if (distance > stopDistance) {

        // Normalize direction
        float dirX = dx / distance;
        float dirZ = dz / distance;

        // Move toward player
        pos.x += dirX * moveSpeed * deltaT;
        pos.z += dirZ * moveSpeed * deltaT;

        // Set walking state
        if (dx < 0)
            actionTrigger = RUNL;
        else
            actionTrigger = RUNR;

        // Animate walking
        animTimer += deltaT;

        if (animTimer >= animSpeed) {
            animTimer = 0;

            currentFrame = (currentFrame == 1) ? 2 : 1;
        }
    }
    else {
        // Stop moving when close to player
        actionTrigger = IDLE;
        currentFrame = 0;
        animTimer = 0;
    }
}

void _Enemy::drawEnms(float deltaT) {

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