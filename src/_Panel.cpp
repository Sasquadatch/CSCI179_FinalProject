#include "_Panel.h"

_Panel::_Panel() {
	pos.x = pos.y = 0;
	pos.z = -8;
	scl.x = scl.y = scl.z = 1;
}

_Panel::~_Panel() {
	delete myTex;
}

void _Panel::initPanel(const char* fileName) {
	myTex->loadTex(fileName);
}

void _Panel::drawPanel() {
	glColor3f(1.0, 1.0, 1.0);	//white base
	myTex->texBind();

	float l = pos.x - scl.x;
	float r = pos.x + scl.x;
	float b = pos.y - scl.y;
	float t = pos.y + scl.y;

	glBegin(GL_QUADS);
	glTexCoord2f(0, 0); glVertex3f(l, t, pos.z);	//top left
	glTexCoord2f(0, 1); glVertex3f(l, b, pos.z);	//bottom left
	glTexCoord2f(1, 1); glVertex3f(r, b, pos.z);	//bottom right
	glTexCoord2f(1, 0); glVertex3f(r, t, pos.z);	//top right
	glEnd();
}

bool _Panel::contains(float x, float y) const {
	return x >= pos.x - scl.x && x <= pos.x + scl.x &&
		y >= pos.y - scl.y && y <= pos.y + scl.y;
}
