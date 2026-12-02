#include "_Bullets.h"

_Bullets::_Bullets() {
	pos.x = pos.y = pos.z = 0;
	dir.x = dir.y = dir.z = 0;
	headCol.r = 1.0; headCol.g = 1.0; headCol.b = 0.6; headCol.a = 1.0;	//yellow
	tailCol.r = 1.0; tailCol.g = 0.5; tailCol.b = 0.0; tailCol.a = 1.0;	//orange
}

_Bullets::~_Bullets() {

}

void _Bullets::fire(vec3 src, vec3 d) {
	pos = src;
	dir = d;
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

		glBegin(GL_LINES);
		glColor3f(tailCol.r, tailCol.g, tailCol.b);
		glVertex3f(pos.x - dir.x * len, pos.y - dir.y * len, pos.z - dir.z * len);
		glColor3f(headCol.r, headCol.g, headCol.b);
		glVertex3f(pos.x, pos.y, pos.z);
		glEnd();

		glLineWidth(1.0);
		glColor3f(1.0, 1.0, 1.0);
		glEnable(GL_TEXTURE_2D);
		glEnable(GL_LIGHTING);
	}
}
