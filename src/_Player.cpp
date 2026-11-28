#include "_Player.h"

_Player::_Player()
{
	pos.x = 3;
	pos.y = -1.2;
	pos.z = 2;
}

_Player::~_Player()
{}

void _Player::initPlayer(const char* filaName, const char* skin, int trigger)
{
	myTex[trigger].loadTex(skin);
	myPlayer[trigger].modelInit(filaName, myTex[trigger].tex);

}

void _Player::initPlayer(const _Anim3D& source, int trigger)
{
	myPlayer[trigger].modelInit(source);
}

void _Player::drawPalyer(float deltaT)
{
	glTranslatef(pos.x, pos.y, pos.z);
	myPlayer[ActionTrigger].display(deltaT);

}
