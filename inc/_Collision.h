#pragma once
#include<_Common.h>


class _Collision {
public:
	_Collision();
	~_Collision();

	bool isLinearCollision(vec2, vec2);		//linear
	bool isPlanarCollision(vec3, vec3);		//Obj with plane
	bool isRadialCollision(vec3, vec3, float, float, float);	//src, des, r1, r2, threshold

	bool isCubicCollision(vec3, vec3);
	bool isSphereCollison(vec3, vec3, float, float, float);	//src, des, r1, r2, threshold

};

