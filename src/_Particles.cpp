#include "_Particles.h"

_Particles::_Particles() {

}

_Particles::~_Particles() {

}

void _Particles::drawParticles() {
	for (int i = 0; i <= numDrops; i++) {
		if (drops[i].isLive) {
			glPushMatrix();
			drawQuads(drops[i].pos);
			glPopMatrix();
		}
	}
}

void _Particles::lifeTime(float deltaT) {
	if (deltaT <= 0.0f) return;

	const float drag = std::exp(-3.5f * deltaT); // rapid explosive deceleration
	const float gravity = 1.8f;                  // gentle downward pull on embers/sparks

	for (int i = 0; i < numDrops; i++) {
		if (drops[i].isLive) {
			// Apply drag and slight gravity
			drops[i].vel.x *= drag;
			drops[i].vel.y = drops[i].vel.y * drag - gravity * deltaT;
			drops[i].vel.z *= drag;

			// Advance position
			drops[i].pos.x += drops[i].vel.x * deltaT;
			drops[i].pos.y += drops[i].vel.y * deltaT;
			drops[i].pos.z += drops[i].vel.z * deltaT;

			// Fade out smoothly over time
			drops[i].t += deltaT;
			drops[i].alpha -= 65.0f * deltaT;

			if (drops[i].alpha <= 0.0f) {
				drops[i].alpha = 0.0f;
				drops[i].isLive = false;
				drops[i].t = 0.0f;
			}
		}
	}
}

void _Particles::genParticles(vec3 mse) {
	newDrops = rand() % 30 + 1;	//generate random number of particles per iteration 
	if (newDrops + numDrops > MAX_PARTICLES) {
		newDrops = MAX_PARTICLES - numDrops;
	}
	for (int i = numDrops; i < (numDrops + newDrops); i++) {
		drops[i].isLive = true;
		drops[i].inRad = randFloat(0.5f, 1.5f);
		drops[i].pos.x = mse.x;
		drops[i].pos.y = mse.y;
		drops[i].pos.z = mse.z;

		// Spherical coordinates in radians for a full 3D burst
		float theta = randFloat(0.0f, 2.0f * PI);
		float cosPhi = randFloat(-1.0f, 1.0f);
		float sinPhi = std::sqrt(max(0.0f, 1.0f - cosPhi * cosPhi));

		// Vary initial blast speed for layered core + outer sparks
		float burstSpeed = randFloat(1.5f, 6.5f);
		drops[i].outRad = burstSpeed;
		drops[i].theta = theta;
		drops[i].t = 0.0f;
		drops[i].alpha = randFloat(70.0f, 100.0f);

		float dirX = sinPhi * std::cos(theta);
		float dirY = cosPhi;
		float dirZ = sinPhi * std::sin(theta);

		drops[i].vel.x = dirX * burstSpeed;
		drops[i].vel.y = dirY * burstSpeed + 0.8f; // slight upward pop
		drops[i].vel.z = dirZ * burstSpeed;

	}
	numDrops += newDrops;
	if (numDrops >= MAX_PARTICLES) {
		numDrops = 0;
	}
}

void _Particles::initParticles(const char* filename) {
	//init models
	initQuad(filename);
}

void _Particles::drawQuads(vec3 qpos) {
	glBlendFunc(GL_SRC_ALPHA, GL_ONE);
	pos = qpos;

	scale.x = 0.05;
	scale.y = 0.05;
	scale.z = 1.0;
	drawQuad();
	glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ZERO);
}