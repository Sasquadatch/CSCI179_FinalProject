#include "_FallingObj.h"

static float rnd(float lo, float hi) {
	return lo + (hi - lo) * (rand() / (float)RAND_MAX);
}

_FallingObj::_FallingObj() {
	pos.x = pos.y = pos.z = 0;
	rot.x = rot.y = rot.z = 0;
	spin.x = spin.y = spin.z = 0;

	radius = 1.0f;
	velY = 0;
	maxVel = 10.0f;
	respawnT = 0;
}

_FallingObj::~_FallingObj() {

}

void _FallingObj::spawn(float range, float minY, float maxY, int types) {
	pos.x = rnd(-range, range);
	pos.y = rnd(minY, maxY);
	pos.z = rnd(-range, range);

	rot.x = rnd(0, 360);
	rot.y = rnd(0, 360);
	rot.z = rnd(0, 360);

	spin.x = rnd(-90, 90);
	spin.y = rnd(-90, 90);
	spin.z = rnd(-90, 90);

	radius = rnd(0.8f, 1.8f);
	velY = rnd(0.0f, 3.0f);
	maxVel = rnd(6.0f, 12.0f);

	type = rand() % types;
	respawnT = 0;
	isLive = true;
}

void _FallingObj::update(float deltaT, float groundY, float skyTop, float range, int types) {
	if (!isLive) {
		respawnT -= deltaT;
		if (respawnT <= 0) spawn(range, skyTop - 25, skyTop - 5, types);
		return;
	}

	velY += GRAVITY * deltaT;	//speed up until drag balances gravity
	if (velY > maxVel) velY = maxVel;

	pos.y -= velY * deltaT;

	rot.x += spin.x * deltaT;
	rot.y += spin.y * deltaT;
	rot.z += spin.z * deltaT;

	if (pos.y - radius <= groundY) spawn(range, skyTop - 25, skyTop - 5, types);	//reached the ground
}

void _FallingObj::drawObj(_ModelLoader* mdl) {
	if (!isLive || !mdl->scene) return;	//nothing to draw without a loaded model

	glPushMatrix();
	glColor3f(1.0, 1.0, 1.0);
	glTranslatef(pos.x, pos.y, pos.z);
	glRotatef(rot.x, 1, 0, 0);
	glRotatef(rot.y, 0, 1, 0);
	glRotatef(rot.z, 0, 0, 1);

	glScalef(radius * mdl->unitScale, radius * mdl->unitScale, radius * mdl->unitScale);
	mdl->recursive_render(mdl->scene, mdl->scene->mRootNode);

	glPopMatrix();
}

void _FallingObj::drawShadow(GLUquadric* quadric, float groundY) {
	if (!isLive) return;

	//sharper and darker as the object comes down
	float h = pos.y - groundY;
	float alpha = 0.5f - h / 80.0f;
	if (alpha <= 0.0f) return;

	glPushMatrix();
	glColor4f(0.0, 0.0, 0.0, alpha);
	glTranslatef(pos.x, groundY + 0.02f, pos.z);
	glRotatef(-90, 1, 0, 0);
	gluDisk(quadric, 0.0, radius * (1.0f + h / 40.0f), 24, 1);
	glPopMatrix();
}
