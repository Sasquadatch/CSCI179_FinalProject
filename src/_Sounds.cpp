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

ISound* _Sounds::playSndTracked(const char* filename) {
	return engine->play2D(filename, false, false, true);
}

void _Sounds::pauseSnd(const char* filename) {
	engine->play2D(filename, true, false);

}

void _Sounds::stopMusic(const char* filename) {

}
