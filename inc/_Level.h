#pragma once
#include<_Common.h>
#include<_TexLdr.h>

#define maxW 64	//largest map the arrays can hold
#define maxH 64
#define numLvls 3
#define cellSz 4.0
#define wallH 5.0

class _Level {
public:
	_Level();
	~_Level();

	char map[maxH][maxW + 1];	//grid of the level being played
	int mapW = 0;	//size of the loaded map
	int mapH = 0;
	int dist[maxH][maxW];	//steps from the flood fill start, -1 = unreachable
	int lvlNum = 0;	//0..numLvls-1
	bool exitOpen = false;	//true when all enemies are dead
	GLuint lvlList = 0;	//display list: floor, walls and roof
	bool roofOn = true;	//prototype: ceiling over every floor cell, R toggles it
	float roofShade = 0.6;	//roof is darker than the walls so it reads as a ceiling

	_TexLdr wallTex[numLvls];
	_TexLdr floorTex[numLvls];
	_TexLdr roofTex[numLvls];

	void initLvl();	//load textures
	void loadLvl(int);	//read map n, check it, build the display list
	bool readMap(const char*);	//file -> map, false if unusable
	void chkLvl();	//print warnings for broken maps
	void floodFill(int, int);	//col, row -> dist
	void buildList();
	void drawLvl();

	char cellAt(float, float);	//x, z -> map char ('#' if outside)
	bool isWall(float, float);	//x, z
	bool isBlocked(float, float, float);	//x, z, radius
	bool hasLOS(vec3, vec3);	//clear line between two points
	vec3 cellPos(int, int);	//col, row -> center of the cell on the floor
	vec3 farCell(int);	//random open floor cell at least n steps from P (farthest cell if none)
};
