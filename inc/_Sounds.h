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
	ISound* playSndTracked(const char*);	//caller can stop() it, and must drop() it
	void pauseSnd(const char*);
	void stopMusic(const char*);
};

