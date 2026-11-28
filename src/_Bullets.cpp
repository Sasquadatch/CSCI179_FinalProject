#include "_Bullets.h"

_Bullets::_Bullets() {
	dest.x = dest.y = dest.z = 0;
	src.x = src.y = src.z = 0;
	pos.x = pos.y = pos.z = 0;
}

_Bullets::~_Bullets() {

}

void _Bullets::initBlt(vec3 pos) {
	src.x = pos.x;
	src.y = pos.y;
	src.z = pos.z;

	this->pos = src;

	t = 0.0f;
	timer = 0.0f;
	actionTrigger = ACTIVE;
	isLive = true;
}

void _Bullets::update(vec3 dPos, float deltaT) {
	if (isLive) {
		dest = dPos;
		t += speed * deltaT;

		if (t >= 1.0f) {	//end of the path, no hit
			t = 0.0f;
			actionTrigger = IDLE;
			isLive = false;
		} else {
			pos.x = src.x + t * (dest.x - src.x);
			pos.y = src.y + t * (dest.y - src.y);
			pos.z = src.z + t * (dest.z - src.z);
		}
	}
}

void _Bullets::drawBlt() {
	if (isLive) {
		//tracer
		float tail = t - 0.015f;
		if (tail < 0.0f) tail = 0.0f;

		glDisable(GL_LIGHTING);
		glDisable(GL_TEXTURE_2D);
		glLineWidth(3.0);

		glBegin(GL_LINES);
		glColor3f(1.0, 0.5, 0.0);
		glVertex3f(src.x + tail * (dest.x - src.x), src.y + tail * (dest.y - src.y), src.z + tail * (dest.z - src.z));
		glColor3f(1.0, 1.0, 0.6);
		glVertex3f(pos.x, pos.y, pos.z);
		glEnd();

		glLineWidth(1.0);
		glColor3f(1.0, 1.0, 1.0);
		glEnable(GL_TEXTURE_2D);
		glEnable(GL_LIGHTING);
	}
}
