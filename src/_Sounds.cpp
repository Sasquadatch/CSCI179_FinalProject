#include "_Sounds.h"

_Sounds::_Sounds() {

}

_Sounds::~_Sounds() {
	engine->drop();
}

void _Sounds::initSnd() {
	if (!engine) {
		cout << "Sound engine failed to initialize" << endl;
	}
}

void _Sounds::playMusic(const char* filename) {
	engine->play2D(filename, true);

}

void _Sounds::playSnd(const char* filename) {
	engine->play2D(filename, false, false);

}

void _Sounds::playSnd(const char* filename, float volume) {
	ISound* s = engine->play2D(filename, false, true, true);	//start paused so the volume is set first
	if (!s) return;
	s->setVolume(volume);
	s->setIsPaused(false);
	s->drop();
}

ISound* _Sounds::playSndTracked(const char* filename) {
	return engine->play2D(filename, false, false, true);
}

void _Sounds::pauseSnd(const char* filename) {
	engine->play2D(filename, true, false);

}

void _Sounds::stopMusic(const char* filename) {

}
