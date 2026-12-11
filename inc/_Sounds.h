#pragma once
#include<_Common.h>

class _Sounds {
public:
	_Sounds();
	~_Sounds();

	ISoundEngine* engine = createIrrKlangDevice();

	void initSnd();
	void playMusic(const char*);
	void playSnd(const char*);
	void playSnd(const char*, float);	//file, volume 0..1
	ISound* playSndTracked(const char*);	//caller can stop() it, and must drop() it
	void pauseSnd(const char*);
	void stopMusic(const char*);
};


//random file from a list, never the same one twice in a row (last holds the previous pick)
inline const char* pickSnd(const char* const* list, int n, int& last) {
	int k = rand() % n;
	if (n > 1 && k == last) k = (k + 1 + rand() % (n - 1)) % n;
	last = k;
	return list[k];
}

//random time in seconds between lo and hi
inline float randSec(float lo, float hi) {
	return lo + (hi - lo) * (rand() / (float)RAND_MAX);
}
