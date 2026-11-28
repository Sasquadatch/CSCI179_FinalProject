#include "_Model.h"

_Model::_Model() {
	pos.x = 0.0;
	pos.y = 0.0;
	pos.z = -6.0;

	scl.x = scl.y = scl.z = 1.0;

	rot.x = rot.y = rot.z = 0.0;

	col.r = 1.0;
	col.g = 1.0;
	col.b = 1.0;
	col.a = 1.0;

}

_Model::~_Model() {

}

void _Model::initModel(const char *fileName) {
	myTex->loadTex(fileName);
}

void _Model::drawModel() {
	glPushMatrix();
	myTex->texBind();

	glColor4f(col.r, col.g, col.b, col.a);

	glTranslatef(pos.x, pos.y, pos.z);

	glRotatef(rot.x, 1, 0, 0);
	glRotatef(rot.y, 0, 1, 0);
	glRotatef(rot.z, 0, 0, 1);

	glScalef(scl.x, scl.y, scl.z);

	//glutSolidTeapot(2.0);


	glPopMatrix();
}
