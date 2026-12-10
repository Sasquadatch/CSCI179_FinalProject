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

void _Weapon::initReload(const char* mdl, const char* skin)
{
	reloadTex.loadTex(skin);
	reloadMdl.modelInit(mdl, reloadTex.tex);
	hasReloadMdl = (reloadMdl.md2 != nullptr);	//load failed: fall back to lowering the gun
	if (!hasReloadMdl) return;

	float m = mirror ? -1.0f : 1.0f;
	reloadMdl.setScale3(viewScale, viewScale, m * viewScale);	//same placement as the gun
}

//play reload model frames first..last once, over len seconds (the range is set per phase)
static void playOnce(_Anim3D& a, int first, int last, float len)
{
	if (!a.md2) return;
	if (last >= a.frameCount()) last = a.frameCount() - 1;
	a.setRange(first, last, false, (last > first && len > 0) ? (last - first) / len : 8.0f);
	a.resetAnim();	//same range again (next shell) wouldn't restart by itself
}

void _Weapon::muzzleEye(float out[3])
{
	//same transform as drawWeapon: translate(offset), rotate 90 about Y, scale (s, s, +-s); sway and dips ignored
	float s = viewScale, m = mirror ? -1.0f : 1.0f;
	float tipX = flashTip[0] - 4;	//flashTip is 4 units past the barrel for the flash
	out[0] = offset.x + m * flashTip[2] * s;
	out[1] = offset.y + flashTip[1] * s;
	out[2] = offset.z - tipX * s;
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
	reloading = false;	//cut short: a magazine gives nothing, shells already in stay in
	phase = RL_NONE;
	phaseTimer = riseTimer = 0;
	stopReq = false;
}

void _Weapon::raise()
{
	reset();
	raiseTimer = raiseTime;
}

bool _Weapon::busy()
{
	return raiseTimer > 0 || reloading;	//firing is covered by the player's fireTimer (= fireDelay)
}

bool _Weapon::canFire()
{
	return mag > 0 && !busy();
}

void _Weapon::refill(int newReserve)
{
	mag = magSize;
	reserve = newReserve;
}

int _Weapon::addAmmo(int n)
{
	if (infiniteReserve || n <= 0) return 0;
	if (maxAmmo > 0) {
		int room = maxAmmo - mag - reserve;
		if (room <= 0) return 0;
		if (n > room) n = room;
	}
	reserve += n;
	return n;
}

bool _Weapon::startReload()
{
	if (reloading || firing || mag >= magSize) return false;
	if (!infiniteReserve && reserve <= 0) return false;

	reloading = true;
	stopReq = false;
	riseTimer = 0;
	if (reloadDip) {	//idle gun dips out of view first
		phase = RL_DIP_OUT;
		phaseTimer = dipTime;
	}
	else beginLoad();
	if (!perShell) sndOut = reloadSound;	//one shell at a time: the sound goes with each shell
	return true;
}

void _Weapon::beginLoad()
{
	phase = RL_LOAD;
	phaseTimer = perShell ? shellTime : reloadTime - (reloadDip ? dipTime : 0);
	if (perShell) playOnce(reloadMdl, loadFirst, loadLast, shellTime);
	else playOnce(reloadMdl, 0, reloadMdl.frameCount() - 1, phaseTimer);
}

void _Weapon::stopReload()
{
	if (perShell && phase == RL_LOAD && mag > 0) stopReq = true;	//finish this shell, then close up
}

bool _Weapon::updateWeapon(float deltaT)
{
	if (firing && gun.isFinished()) {	//fire animation done: back to idle
		gun.setFrame(idleFrame);
		firing = false;
	}

	if (!reloading) {	//empty magazine: reload by itself once the last shot's animation is done
		return (mag == 0 && raiseTimer <= 0 && startReload());
	}

	if (riseTimer > 0) riseTimer -= deltaT;
	phaseTimer -= deltaT;
	if (phaseTimer > 0) return false;

	if (phase == RL_DIP_OUT) {	//out of view: swap to the reload model, which comes back up
		beginLoad();
		riseTimer = dipTime;
		return false;
	}

	if (phase == RL_LOAD && perShell) {	//one shell in
		mag++;
		if (!infiniteReserve) reserve--;
		sndOut = reloadSound;
		bool more = mag < magSize && (infiniteReserve || reserve > 0) && !stopReq;
		if (more) {
			phaseTimer += shellTime;
			playOnce(reloadMdl, loadFirst, loadLast, shellTime);
		}
		else {	//close up: back to the ready pose
			phase = RL_EXIT;
			phaseTimer = exitTime;
			playOnce(reloadMdl, exitFirst, exitLast, exitTime);
		}
		return true;
	}

	if (phase == RL_EXIT) {	//shell reload finished: back in the ready pose, pump sound
		sndOut = reloadEndSound;
	}
	else {	//magazine reload finished: fill it from the reserve
		int take = magSize - mag;
		if (!infiniteReserve && take > reserve) take = reserve;
		mag += take;
		if (!infiniteReserve) reserve -= take;
		sndOut = reloadEndSound;
	}
	reloading = false;
	phase = RL_NONE;
	phaseTimer = riseTimer = 0;
	if (!hasReloadMdl) raiseTimer = raiseTime;	//no reload model: the gun comes back up
	return true;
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

	//reload: the idle gun dips out, the reload model comes back up (or the gun stays down without one)
	bool showReload = false;
	if (reloading) {
		if (phase == RL_DIP_OUT) drop += raiseDrop * (1 - phaseTimer / dipTime);
		else if (!hasReloadMdl) drop += raiseDrop;
		else {
			showReload = true;
			if (riseTimer > 0) drop += raiseDrop * riseTimer / dipTime;
		}
	}
	glTranslatef(offset.x + cam->bobAmount * bobX * cos(ph),
		offset.y - cam->bobAmount * bobY * fabs(sin(ph)) - drop,
		offset.z);
	glRotatef(90, 0, 1, 0);	//model forward (+X) -> camera forward (-Z)

	glColor4f(1, 1, 1, 1);
	if (showReload) reloadMdl.display(deltaT);
	else gun.display(deltaT);	//applies viewScale (and the mirror)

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
