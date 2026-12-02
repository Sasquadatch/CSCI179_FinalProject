#include "_KbMs.h"

_KbMs::_KbMs() {
	isMseTra = false;
	isMseRot = false;

	for (int i = 0; i < 256; i++) keyHeld[i] = false;
}

_KbMs::~_KbMs() {

}

void _KbMs::keyPressed(_Model* mdl) {
	switch (wparam) {
		case VK_LEFT:
			mdl->rot.y -= 1.0;
			break;
		case VK_RIGHT:
			mdl->rot.y += 1.0;
			break;
		case VK_UP:
			mdl->rot.x -= 1.0;
			break;
		case VK_DOWN:
			mdl->rot.x += 1.0;
			break;
		default:
			break;
	}

}

void _KbMs::keyPressed(_Player* mdl) {
	switch (wparam)
	{
	case VK_LEFT:
		mdl->ActionTrigger = mdl->STAND;
		break;
	case VK_RIGHT:
		mdl->ActionTrigger = mdl->ELBOW;
		break;
	case VK_UP:
		mdl->ActionTrigger = mdl->WALK;
		break;
	case VK_DOWN:
		mdl->ActionTrigger = mdl->JUMP;
		break;
	case VK_SPACE:
		mdl->ActionTrigger = mdl->CLIMB;
	default:
		break;

	}
}

void _KbMs::keyPressed(_SkyBx* sky) {
	switch (wparam) {
	case VK_LEFT:
		sky->rot.y -= 1.0;
		break;
	case VK_RIGHT:
		sky->rot.y += 1.0;
		break;
	case VK_UP:
		sky->rot.x -= 1.0;
		break;
	case VK_DOWN:
		sky->rot.x += 1.0;
		break;
	default:
		break;
	}
}

void _KbMs::keyPressed(_Camera* cam, float deltaT) {
	bool keysMove = keyHeld[0x57] || keyHeld[0x53] || keyHeld[65] || keyHeld[68];

	cam->isSprinting = keyHeld[VK_SHIFT] && keysMove;	//shift
	cam->step = cam->walkSpeed * (cam->isSprinting ? cam->sprintMult : 1.0f);

	float fwd = (float)keyHeld[0x57] - (float)keyHeld[0x53];	//w - s
	float side = (float)keyHeld[68] - (float)keyHeld[65];	//d - a
	cam->slide(deltaT, fwd, side);	//momentum: keeps gliding a little after release

	if (keyHeld[VK_SPACE]) cam->jump();	//space

	bool moving = (cam->velX * cam->velX + cam->velZ * cam->velZ) > 1.0;	//bob fades with the glide
	cam->updateHeight(deltaT, moving);

	if (keyHeld[VK_LEFT]) cam->rot.x -= 90.0 * deltaT;
	if (keyHeld[VK_RIGHT]) cam->rot.x += 90.0 * deltaT;
	if (keyHeld[VK_UP]) cam->rot.y += 60.0 * deltaT;
	if (keyHeld[VK_DOWN]) cam->rot.y -= 60.0 * deltaT;

	cam->rotateXY();
}

void _KbMs::keyPressed(_Prlx* prlx) {
	switch (wparam) {
	case VK_LEFT:
		prlx->xMin += prlx->speed;
		prlx->xMax += prlx->speed;
		//prlx->scrlPrlx(false, "left", prlx->speed);
		break;
	case VK_RIGHT:		
		prlx->xMin -= prlx->speed;
		prlx->xMax -= prlx->speed;
		//prlx->scrlPrlx(false, "right", prlx->speed);
		break;
	case VK_UP:
		prlx->yMin -= prlx->speed;
		prlx->yMax -= prlx->speed;
		//prlx->scrlPrlx(false, "up", prlx->speed);
		break;
	case VK_DOWN:
		prlx->yMin += prlx->speed;
		prlx->yMax += prlx->speed;
		//prlx->scrlPrlx(false, "down", prlx->speed);
		break;
	default:
		break;
	}
}

void _KbMs::keyDown() {
	if (wparam < 256) keyHeld[wparam] = true;
}

void _KbMs::keyUp() {
	if (wparam < 256) keyHeld[wparam] = false;
}

void _KbMs::mouseEventDown(_Model* mdl, double x, double y) {
	prevMx = x;
	prevMy = y;

	switch (wparam) {
		case MK_LBUTTON:
			isMseRot = true;
			break;
		case MK_RBUTTON:
			isMseTra = true;
			break;
		case MK_MBUTTON:
			break;
		default:
			break;
	}
}

void _KbMs::mouseEventUp() {
	isMseTra = false;
	isMseRot = false;
}

void _KbMs::mouseMove(_Model* mdl, double x, double y) {
	if (isMseRot) {
		mdl->rot.y += (x - prevMx) / 3.0;
		mdl->rot.x -= (prevMy - y) / 3.0;
	}
	if (isMseTra) {
		mdl->pos.x += (x - prevMx) / 100.0;
		mdl->pos.y -= (y - prevMy) / 100.0;
	}
	prevMx = x;
	prevMy = y;
}

void _KbMs::mouseWheel(_Model* mdl, double delta) {
	mdl->pos.z +=  delta / 100.0;
}

void _KbMs::mouseMove(_Camera* cam, double dx, double dy) {
	cam->rot.x += dx * 0.15;
	cam->rot.y -= dy * 0.15;
	cam->rotateXY();
}
