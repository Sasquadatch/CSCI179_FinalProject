#pragma once
#include<_Common.h>
#include<_Anim3D.h>
#include<_TexLdr.h>

#define numberOfEnemyActions 5

class _Enemy {
public:
	_Enemy();
	~_Enemy();

	void initEnms(const char*, const char*, int);	//mdl path, skin path, actiontrigger
	void initEnms(const _Anim3D&, int);	//already-loaded model, actiontrigger
	void update(float, vec3&, vec3&);	//timer, pos, player pos
	void drawEnms(float);	//timer

	_Anim3D Enms[numberOfEnemyActions];
	_TexLdr myTex[numberOfEnemyActions];

	enum enemyState {IDLE, RUNL, RUNR, ATTACK, DIE};

	vec3 pos;	//enemy pos
	vec3 siz;	//size of enemy
	bool active = false;	//aware state
	int actionTrigger = IDLE;
};

