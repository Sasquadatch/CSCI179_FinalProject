#include "_Bullets.h"

_Bullets::_Bullets() {
	pos.x = pos.y = pos.z = 0;
	dir.x = dir.y = dir.z = 0;
	visOff.x = visOff.y = visOff.z = 0;
	headCol.r = 1.0; headCol.g = 1.0; headCol.b = 0.6; headCol.a = 1.0;	//yellow
	tailCol.r = 1.0; tailCol.g = 0.5; tailCol.b = 0.0; tailCol.a = 1.0;	//orange
}

_Bullets::~_Bullets() {

}

void _Bullets::fire(vec3 src, vec3 d) {
	pos = src;
	dir = d;
	visOff.x = visOff.y = visOff.z = 0;	//_Scene sets it after fire
	life = 0;
	actionTrigger = ACTIVE;
	isLive = true;
}

void _Bullets::update(float deltaT) {
	if (isLive) {
		pos.x += dir.x * speed * deltaT;
		pos.y += dir.y * speed * deltaT;
		pos.z += dir.z * speed * deltaT;

		life += deltaT;
		if (life > maxLife) {	//flew too far, no hit
			actionTrigger = IDLE;
			isLive = false;
		}
	}
}

void _Bullets::drawBlt() {
	if (isLive) {
		float len = life * speed;	//no tail behind the gun
		if (len > tail) len = tail;

		glDisable(GL_LIGHTING);
		glDisable(GL_TEXTURE_2D);
		glLineWidth(3.0);

		//the tracer leaves from the muzzle and blends onto the real path (the one used for hits)
		float d = life * speed;	//distance flown by the head
		float kHead = 1.0f - d / blendDist;
		float kTail = 1.0f - (d - len) / blendDist;
		if (kHead < 0) kHead = 0;
		if (kTail < 0) kTail = 0;
		if (kTail > 1) kTail = 1;

		glBegin(GL_LINES);
		glColor3f(tailCol.r, tailCol.g, tailCol.b);
		glVertex3f(pos.x - dir.x * len + visOff.x * kTail, pos.y - dir.y * len + visOff.y * kTail, pos.z - dir.z * len + visOff.z * kTail);
		glColor3f(headCol.r, headCol.g, headCol.b);
		glVertex3f(pos.x + visOff.x * kHead, pos.y + visOff.y * kHead, pos.z + visOff.z * kHead);
		glEnd();

		glLineWidth(1.0);
		glColor3f(1.0, 1.0, 1.0);
		glEnable(GL_TEXTURE_2D);
		glEnable(GL_LIGHTING);
	}
}
