#include "_Enemy.h"

_Enemy::_Enemy() {
	pos.x = 0;
	pos.y = -2;
	pos.z = -5;
	siz.x = siz.y = siz.z = 1;

}

_Enemy::~_Enemy() {

}

void _Enemy::initEnms(const char* filename, const char* skinname, int trigger) {
	myTex[trigger].loadTex(skinname);
	Enms[trigger].modelInit(filename, myTex[trigger].tex);
}

void _Enemy::initEnms(const _Anim3D& source, int trigger) {
	Enms[trigger].modelInit(source);
}

void _Enemy::update(float deltaT, vec3& uPos, vec3& pPos) {
	if (actionTrigger == RUNL) {
		pos.x -= deltaT;
	}
	if (pos.x <= -5) {
		actionTrigger = RUNR;
	}
	if (actionTrigger == RUNR) {
		pos.x += deltaT;
	}
	if (pos.x >= 5) {
		actionTrigger = RUNL;
	}
}

void _Enemy::drawEnms(float deltaT) {
	glTranslatef(pos.x, pos.y, pos.z);
	glScalef(siz.x, siz.y, siz.z);
	Enms[actionTrigger].display(deltaT);
}
