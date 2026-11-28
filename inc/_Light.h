#pragma once
#include <_Common.h>
class _Light {

	public:
		_Light();
		~_Light();
		const float lightAmb[4] = {0.4, 0.4, 0.4, 1};
		const float lightDif[4] = {1.0, 1.4, 1.4, 1};
		const float lightSpc[4] = {1.0, 1.0, 1.0, 1};
		const float lightPos[4] = {1.4, 2.4, 7.4, 1};

		const float matAmb[4] = {1.0, 1.0, 1.0, 1};
		const float matDif[4] = {1.0, 1.4, 1.4, 1};
		const float matSpc[4] = {1.0, 1.0, 1.0, 1};
		const float shine[2] = {100.0, 0.0};

		void setLight(GLenum);
		void moveLight(float);
		float angle = 0;
		float timer = 0;
		GLenum light0;
	private:

};

