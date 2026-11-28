#include "_Prlx.h"

_Prlx::_Prlx() {
	xMin = 0.0;
	xMax = 1.0;
	yMin = 0.0;
	yMax = 1.0;
}

_Prlx::~_Prlx() {

}

void _Prlx::drwBkgnd(float width, float height) {
	glDisable(GL_LIGHTING);			//DO NOT USE - BAD JUJU
	glColor3f(1.0f, 1.0f, 1.0f);	//TESTING ONLY

	bckTex->texBind();

	glBegin(GL_POLYGON);

	glTexCoord2f(xMin, yMax);
	glVertex3f(-width / height, -1, -6);

	glTexCoord2f(xMax, yMax);
	glVertex3f(width / height, -1, -6);

	glTexCoord2f(xMax, yMin);
	glVertex3f(width / height, 1, -6);

	glTexCoord2f(xMin, yMin);
	glVertex3f(-width / height, 1, -6);

	glEnd();
	glEnable(GL_LIGHTING);
}

void _Prlx::initPrlx(const char* filename) {
	bckTex->loadTex(filename);
}

void _Prlx::scrlPrlx(bool Auto, string dir, float spd, float delta) {
	timer += delta;

	if (Auto && timer > 0.05) {
		timer = 0.0;
		if (dir == "left") {
			xMin += spd;
			xMax += spd;
		}

		if (dir == "right") {
			xMin -= spd;
			xMax -= spd;
		}

		if (dir == "up") {
			yMin -= spd;
			yMax -= spd;
		}

		if (dir == "down") {
			yMin += spd;
			yMax += spd;
		}
	}
}
