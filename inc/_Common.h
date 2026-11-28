#pragma once

#include<GL/glew.h>
#include<Windows.h>
#include<iostream>
#include<gl/GL.h>
#include<time.h>
#include<math.h>
#include <stdlib.h>
//#include<GL/glut.h>
#include<SOIL.h>
#include<fstream>
#include<chrono>
#include<SNDS/irrKlang.h>

#pragma comment(lib, "irrKlang.lib")	//link dll and lib

using namespace irrklang;

#define PI 3.14159
#define GLEW_STATIC
#define GRAVITY 9.81

typedef struct {
	GLdouble x;
	GLdouble y;
	GLdouble z;
}vec3;

typedef struct {
	float x;
	float y;
}vec2;

typedef struct {
	float r;
	float g;
	float b;
	float a;
}col4;

using namespace std;