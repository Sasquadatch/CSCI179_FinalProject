#include "_Weapon.h"

_Weapon::_Weapon()
{
	offset.x = 0;
	offset.y = 0;
	offset.z = -0.6;	//pushed forward so the recoil frames stay past the near plane
}

_Weapon::~_Weapon()
{
}

void _Weapon::initWeapon(const char* gunMdl, const char* gunSkin, const char* flashMdl, const char* flashSkin)
{
	gunTex.loadTex(gunSkin);
	gun.modelInit(gunMdl, gunTex.tex);
	flashTex.loadTex(flashSkin);
	flash.modelInit(flashMdl, flashTex.tex);

	float m = mirror ? -1.0f : 1.0f;	//negative scale on the model's side axis mirrors it
	gun.setScale3(viewScale, viewScale, m * viewScale);
	float fs = viewScale * flashScale;
	flash.setScale3(fs, fs, m * fs);
	flash.setFrame(0);
	reset();

	//the flash model isn't placed for this gun, so it's moved onto the barrel tip:
	//the tip is the average of the frontmost vertices of the idle frame
	if (gun.md2 && flash.md2) {
		const Md2Frame& f = gun.md2->frames[idleFrame];
		float tipX = -1e9f;
		for (int i = 0; i < gun.md2->numVerts; i++) if (f.positions[i * 3] > tipX) tipX = f.positions[i * 3];

		float y = 0, z = 0;
		int n = 0;
		for (int i = 0; i < gun.md2->numVerts; i++) {
			if (f.positions[i * 3] > tipX - 2) {
				y += f.positions[i * 3 + 1];
				z += f.positions[i * 3 + 2];
				n++;
			}
		}
		flashTip[0] = tipX + 4;	//just past the tip
		flashTip[1] = y / n;
		flashTip[2] = z / n;
		for (int k = 0; k < 3; k++) flashMid[k] = (flash.md2->minB[k] + flash.md2->maxB[k]) * 0.5f;
	}
}

void _Weapon::fire()
{
	int frames = fireLast - fireFirst + 1;
	gun.setRange(fireFirst, fireLast, false, frames / fireDelay);
	gun.resetAnim();	//setRange only restarts when the range changes
	firing = true;
	flashTimer = flashTime;
}

void _Weapon::reset()
{
	gun.setFrame(idleFrame);
	firing = false;
	flashTimer = 0;
	raiseTimer = 0;
}

void _Weapon::raise()
{
	reset();
	raiseTimer = raiseTime;
}

bool _Weapon::busy()
{
	return raiseTimer > 0;	//firing is covered by the player's fireTimer (= fireDelay)
}

void _Weapon::drawWeapon(float deltaT, _Camera* cam)
{
	if (firing && gun.isFinished()) {	//animation done: back to idle
		gun.setFrame(idleFrame);
		firing = false;
	}
	if (raiseTimer > 0) {
		raiseTimer -= deltaT;
		if (raiseTimer < 0) raiseTimer = 0;
	}

	glClear(GL_DEPTH_BUFFER_BIT);	//the gun is always in front: never sinks into walls

	glPushMatrix();
	glLoadIdentity();	//eye space: fixed to the camera

	//Doom style sway: side to side and dipping, at half the head bob rate
	float ph = cam->bobPhase * 0.5f;
	float drop = (raiseTime > 0) ? raiseDrop * raiseTimer / raiseTime : 0;
	glTranslatef(offset.x + cam->bobAmount * bobX * cos(ph),
		offset.y - cam->bobAmount * bobY * fabs(sin(ph)) - drop,
		offset.z);
	glRotatef(90, 0, 1, 0);	//model forward (+X) -> camera forward (-Z)

	glColor4f(1, 1, 1, 1);
	gun.display(deltaT);	//applies viewScale (and the mirror)

	if (flashTimer > 0) {
		glPushAttrib(GL_ENABLE_BIT | GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
		glDisable(GL_LIGHTING);
		glEnable(GL_BLEND);
		glBlendFunc(GL_SRC_ALPHA, GL_ONE);	//additive: the black around the flash adds nothing
		glDepthMask(GL_FALSE);

		//centre of the flash on the barrel tip (gun and flash have different scales)
		float s = viewScale, fs = viewScale * flashScale, m = mirror ? -1.0f : 1.0f;
		glTranslatef(flashTip[0] * s - flashMid[0] * fs,
			flashTip[1] * s - flashMid[1] * fs,
			m * (flashTip[2] * s - flashMid[2] * fs));
		flash.display(deltaT);

		glPopAttrib();
		flashTimer -= deltaT;
	}

	glPopMatrix();
}
