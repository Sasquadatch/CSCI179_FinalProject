#pragma once
#include<_Common.h>
#include<_TexLdr.h>

#define maxW 64	//largest map the arrays can hold
#define maxH 64
#define numLvls 6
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
	bool roofOn = true;	//ceiling over every floor cell
	float roofShade = 0.6;	//roof is darker than the walls so it reads as a ceiling

	//exit button: on the wall next to the X tile, F while standing on X starts the teleport
	bool hasBtn = false;	//false if no wall touches the exit tile
	vec3 btnPos;	//center of the button on the wall face
	vec3 btnNrm;	//points from the wall into the exit cell (x/z only)
	float btnW = 1.6;	//button size
	float btnH = 1.6;
	float btnY = 2.0;	//height of the button center, about eye level
	float tpCharge = 0;	//0..1 teleport progress, set by _Scene, drawn on the exit tile
	_TexLdr btnOffTex;	//switch before it is pressed
	_TexLdr btnOnTex;	//switch while the teleport is running

	_TexLdr wallTex[numLvls];
	_TexLdr floorTex[numLvls];
	_TexLdr roofTex[numLvls];

	void initLvl();	//load textures
	void loadLvl(int);	//read map n, check it, build the display list
	bool readMap(const char*);	//file -> map, false if unusable
	void chkLvl();	//print warnings for broken maps
	void floodFill(int, int);	//col, row -> dist
	void buildList();
	void findBtn();	//put the button on a wall next to X
	void drawBtn();
	bool onExit(float, float);	//x, z is on the exit tile
	bool facingBtn(vec3, vec3);	//eye, look point: looking at the button's wall
	void drawLvl();

	char cellAt(float, float);	//x, z -> map char ('#' if outside)
	bool isWall(float, float);	//x, z
	bool isBlocked(float, float, float);	//x, z, radius
	bool hasLOS(vec3, vec3);	//clear line between two points
	bool clearWalk(vec3, vec3, float);	//a, b, radius: a body this wide can walk the straight line a -> b
	bool cellOpen(int, int);	//col, row is inside the map and not a wall
	void distFrom(int, int, int d[maxH][maxW]);	//col, row -> d: BFS steps to every cell, -1 = unreachable
	int findPath(vec3, vec3, vec3*, int, int);	//from, to, out waypoints (cell centers), max points, tie-break preference 0..3 -> number of points
	vec3 cellPos(int, int);	//col, row -> center of the cell on the floor
	vec3 farCell(int);	//random open floor cell at least n steps from P (farthest cell if none)
};
