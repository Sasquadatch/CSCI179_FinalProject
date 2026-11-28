#include "_Light.h"

_Light::_Light() {

}

_Light::~_Light() {

}

void _Light::setLight(GLenum light) {
	glEnable(GL_NORMALIZE);
	glEnable(GL_COLOR_MATERIAL);
	glEnable(GL_LIGHTING);
	glEnable(light);

	glLightfv(light, GL_AMBIENT, lightAmb);
	glLightfv(light, GL_DIFFUSE, lightDif);
	glLightfv(light, GL_SPECULAR, lightSpc);
	glLightfv(light, GL_POSITION, lightPos);

	glMaterialfv(GL_FRONT, GL_AMBIENT, matAmb);
	glMaterialfv(GL_FRONT, GL_DIFFUSE, matDif);
	glMaterialfv(GL_FRONT, GL_SPECULAR, matSpc);
	glMaterialfv(GL_FRONT, GL_SHININESS, shine);

	light0 = light;

}

void _Light::moveLight(float deltaT) {
	timer += deltaT;
	if (timer > 0.05) { //animation timer
		angle += 5.0; 
		timer = 0;
	}
	glPushMatrix();

	glRotatef(angle, 0.0, 1.0, 0.0);	//rotate light y-axis
	glLightfv(light0, GL_POSITION, lightPos);	//position light

	glPopMatrix();
}
