#include "_Level.h"
#include<string>

const char* lvlFile[numLvls] = {"lvl/level1.txt", "lvl/level2.txt", "lvl/level3.txt"};
const char* wallFile[numLvls] = {"img/lvl/wall1.jpg", "img/lvl/wall2.jpg", "img/lvl/wall3.jpg"};	//brick, metal, rock
const char* floorFile[numLvls] = {"img/lvl/floor1.jpg", "img/lvl/floor2.jpg", "img/lvl/floor3.jpg"};	//stone slabs, concrete tiles, dark brick
const char* roofFile[numLvls] = {"img/lvl/roof1.jpg", "img/lvl/roof2.jpg", "img/lvl/roof3.jpg"};	//wood logs, riveted metal, concrete planks
const float lvlTint[numLvls][3] = {
	{1.0, 1.0, 1.0},
	{0.7, 0.8, 1.0},	//cold blue
	{1.0, 0.7, 0.6}	//hot red
};
const char* fallbackMap[5] = {	//used when a level file cannot be read
	"#####",
	"#P..#",
	"#...#",
	"#..X#",
	"#####"
};

_Level::_Level() {

}

_Level::~_Level() {
	//lvlList is not deleted here: the GL context is already gone
}

void _Level::initLvl() {
	for (int i = 0; i < numLvls; i++) {
		wallTex[i].loadTex(wallFile[i]);
		floorTex[i].loadTex(floorFile[i]);
		roofTex[i].loadTex(roofFile[i]);
	}
}

bool _Level::readMap(const char* fileName) {
	ifstream in(fileName);
	if (!in.is_open()) {
		cout << "Cannot open level file: " << fileName << endl;
		return false;
	}

	mapW = 0;
	mapH = 0;
	string line;
	while (getline(in, line)) {
		if (!line.empty() && line[line.size() - 1] == '\r') line.erase(line.size() - 1);	//Windows line ending
		if (line.empty()) continue;

		if (mapH == 0) mapW = (int)line.size();	//first row sets the width
		if ((int)line.size() != mapW) {
			cout << fileName << ": row " << mapH << " is " << line.size() << " wide, expected " << mapW << endl;
			return false;
		}
		if (mapW > maxW || mapH >= maxH) {
			cout << fileName << ": map is bigger than " << maxW << "x" << maxH << endl;
			return false;
		}
		for (int c = 0; c <= mapW; c++) map[mapH][c] = line.c_str()[c];	//includes the '\0'
		mapH++;
	}

	if (mapW < 3 || mapH < 3) {
		cout << fileName << ": map is smaller than 3x3" << endl;
		return false;
	}
	return true;
}

void _Level::loadLvl(int n) {
	lvlNum = n;
	exitOpen = false;

	if (!readMap(lvlFile[n])) {	//keep running on a small room
		MessageBox(NULL, lvlFile[n], "LEVEL LOADER ERROR", MB_OK | MB_ICONSTOP | MB_TOPMOST | MB_SETFOREGROUND);
		mapW = 5;
		mapH = 5;
		for (int r = 0; r < mapH; r++) {
			for (int c = 0; c <= mapW; c++) map[r][c] = fallbackMap[r][c];
		}
	}

	chkLvl();
	buildList();
}

void _Level::floodFill(int c0, int r0) {
	static int qc[maxW * maxH], qr[maxW * maxH];	//queue: every cell is added at most once
	const int dc[4] = {1, -1, 0, 0};
	const int dr[4] = {0, 0, 1, -1};

	for (int r = 0; r < maxH; r++) {
		for (int c = 0; c < maxW; c++) dist[r][c] = -1;
	}
	if (c0 < 0 || c0 >= mapW || r0 < 0 || r0 >= mapH || map[r0][c0] == '#') return;

	int head = 0, tail = 0;
	dist[r0][c0] = 0;
	qc[tail] = c0; qr[tail] = r0; tail++;

	while (head < tail) {
		int c = qc[head], r = qr[head];
		head++;

		for (int k = 0; k < 4; k++) {
			int nc = c + dc[k], nr = r + dr[k];
			if (nc < 0 || nc >= mapW || nr < 0 || nr >= mapH) continue;
			if (map[nr][nc] == '#' || dist[nr][nc] != -1) continue;

			dist[nr][nc] = dist[r][c] + 1;
			qc[tail] = nc; qr[tail] = nr; tail++;
		}
	}
}

void _Level::chkLvl() {	//warnings only: the level still loads
	int nP = 0, nX = 0, pc = -1, pr = -1;
	bool border = true;

	for (int r = 0; r < mapH; r++) {
		for (int c = 0; c < mapW; c++) {
			if (map[r][c] == 'P') { nP++; pc = c; pr = r; }
			if (map[r][c] == 'X') nX++;
			if ((r == 0 || r == mapH - 1 || c == 0 || c == mapW - 1) && map[r][c] != '#') border = false;
		}
	}
	if (nP != 1) cout << "Level " << lvlNum + 1 << ": " << nP << " player starts, expected 1" << endl;
	if (nX != 1) cout << "Level " << lvlNum + 1 << ": " << nX << " exits, expected 1" << endl;
	if (!border) cout << "Level " << lvlNum + 1 << ": border is not all walls" << endl;

	floodFill(pc, pr);
	for (int r = 0; r < mapH; r++) {
		for (int c = 0; c < mapW; c++) {
			if (map[r][c] != '#' && map[r][c] != '.' && dist[r][c] == -1) {
				cout << "Level " << lvlNum + 1 << ": '" << map[r][c] << "' at col " << c << " row " << r << " cannot be reached" << endl;
			}
		}
	}
}

char _Level::cellAt(float x, float z) {
	int c = (int)floor(x / cellSz);
	int r = (int)floor(z / cellSz);
	if (c < 0 || c >= mapW || r < 0 || r >= mapH) return '#';
	return map[r][c];
}

bool _Level::isWall(float x, float z) {
	return (cellAt(x, z) == '#');
}

bool _Level::isBlocked(float x, float z, float r) {	//check the 4 corners of a box around the point
	return (isWall(x - r, z - r) || isWall(x + r, z - r) ||
			isWall(x - r, z + r) || isWall(x + r, z + r));
}

bool _Level::hasLOS(vec3 a, vec3 b) {	//walk the line in half unit steps
	float dx = b.x - a.x;
	float dz = b.z - a.z;
	float len = sqrt(dx * dx + dz * dz);
	int steps = (int)(len / 0.5) + 1;

	for (int i = 1; i < steps; i++) {
		float t = (float)i / steps;
		if (isWall(a.x + dx * t, a.z + dz * t)) return false;
	}
	return true;
}

vec3 _Level::cellPos(int c, int r) {
	vec3 p;
	p.x = c * cellSz + cellSz / 2.0;
	p.y = 0;
	p.z = r * cellSz + cellSz / 2.0;
	return p;
}

vec3 _Level::farCell(int minSteps) {	//uses dist from P, filled by chkLvl when the level loads
	int count = 0, bestC = -1, bestR = -1, bestD = -1;
	for (int r = 0; r < mapH; r++) {
		for (int c = 0; c < mapW; c++) {
			if (map[r][c] != '.' || dist[r][c] < 0) continue;
			if (dist[r][c] >= minSteps) count++;
			if (dist[r][c] > bestD) { bestD = dist[r][c]; bestC = c; bestR = r; }
		}
	}

	if (count > 0) {	//pick the k-th far cell
		int k = rand() % count;
		for (int r = 0; r < mapH; r++) {
			for (int c = 0; c < mapW; c++) {
				if (map[r][c] != '.' || dist[r][c] < minSteps) continue;
				if (k-- == 0) return cellPos(c, r);
			}
		}
	}
	if (bestC >= 0) return cellPos(bestC, bestR);
	return cellPos(1, 1);	//no open cell at all
}

void _Level::buildList() {
	const float* t = lvlTint[lvlNum];

	if (lvlList) glDeleteLists(lvlList, 1);
	lvlList = glGenLists(1);
	glNewList(lvlList, GL_COMPILE);

	//floor: one quad per walkable cell
	floorTex[lvlNum].texBind();
	glColor3f(t[0], t[1], t[2]);
	glBegin(GL_QUADS);
	for (int r = 0; r < mapH; r++) {
		for (int c = 0; c < mapW; c++) {
			if (map[r][c] == '#') continue;
			float x0 = c * cellSz, x1 = x0 + cellSz;
			float z0 = r * cellSz, z1 = z0 + cellSz;
			glTexCoord2f(0, 0); glVertex3f(x0, 0, z0);
			glTexCoord2f(1, 0); glVertex3f(x1, 0, z0);
			glTexCoord2f(1, 1); glVertex3f(x1, 0, z1);
			glTexCoord2f(0, 1); glVertex3f(x0, 0, z1);
		}
	}
	glEnd();

	//walls: only faces that touch a non-wall cell
	wallTex[lvlNum].texBind();
	glBegin(GL_QUADS);
	for (int r = 0; r < mapH; r++) {
		for (int c = 0; c < mapW; c++) {
			if (map[r][c] != '#') continue;

			float x0 = c * cellSz, x1 = x0 + cellSz;
			float z0 = r * cellSz, z1 = z0 + cellSz;

			if (r > 0 && map[r - 1][c] != '#') {	//north face
				glColor3f(t[0], t[1], t[2]);
				glTexCoord2f(0, 1); glVertex3f(x1, 0, z0);
				glTexCoord2f(1, 1); glVertex3f(x0, 0, z0);
				glTexCoord2f(1, 0); glVertex3f(x0, wallH, z0);
				glTexCoord2f(0, 0); glVertex3f(x1, wallH, z0);
			}
			if (r < mapH - 1 && map[r + 1][c] != '#') {	//south face
				glColor3f(t[0], t[1], t[2]);
				glTexCoord2f(0, 1); glVertex3f(x0, 0, z1);
				glTexCoord2f(1, 1); glVertex3f(x1, 0, z1);
				glTexCoord2f(1, 0); glVertex3f(x1, wallH, z1);
				glTexCoord2f(0, 0); glVertex3f(x0, wallH, z1);
			}
			if (c > 0 && map[r][c - 1] != '#') {	//west face
				glColor3f(t[0] * 0.75, t[1] * 0.75, t[2] * 0.75);
				glTexCoord2f(0, 1); glVertex3f(x0, 0, z0);
				glTexCoord2f(1, 1); glVertex3f(x0, 0, z1);
				glTexCoord2f(1, 0); glVertex3f(x0, wallH, z1);
				glTexCoord2f(0, 0); glVertex3f(x0, wallH, z0);
			}
			if (c < mapW - 1 && map[r][c + 1] != '#') {	//east face
				glColor3f(t[0] * 0.75, t[1] * 0.75, t[2] * 0.75);
				glTexCoord2f(0, 1); glVertex3f(x1, 0, z1);
				glTexCoord2f(1, 1); glVertex3f(x1, 0, z0);
				glTexCoord2f(1, 0); glVertex3f(x1, wallH, z0);
				glTexCoord2f(0, 0); glVertex3f(x1, wallH, z1);
			}
		}
	}
	glEnd();

	//roof: one quad per walkable cell at the top of the walls
	if (roofOn) {
		roofTex[lvlNum].texBind();
		glColor3f(t[0] * roofShade, t[1] * roofShade, t[2] * roofShade);
		glBegin(GL_QUADS);
		for (int r = 0; r < mapH; r++) {
			for (int c = 0; c < mapW; c++) {
				if (map[r][c] == '#') continue;
				float x0 = c * cellSz, x1 = x0 + cellSz;
				float z0 = r * cellSz, z1 = z0 + cellSz;
				glTexCoord2f(0, 0); glVertex3f(x0, wallH, z0);
				glTexCoord2f(0, 1); glVertex3f(x0, wallH, z1);
				glTexCoord2f(1, 1); glVertex3f(x1, wallH, z1);
				glTexCoord2f(1, 0); glVertex3f(x1, wallH, z0);
			}
		}
		glEnd();
	}

	glEndList();
}

void _Level::drawLvl() {
	glDisable(GL_LIGHTING);
	glCallList(lvlList);	//floor and walls

	//exit tile: drawn every frame because it turns from red (locked) to green (open)
	glDisable(GL_TEXTURE_2D);
	for (int r = 0; r < mapH; r++) {
		for (int c = 0; c < mapW; c++) {
			if (map[r][c] != 'X') continue;
			float x0 = c * cellSz, x1 = x0 + cellSz;
			float z0 = r * cellSz, z1 = z0 + cellSz;

			if (exitOpen) glColor3f(0.0, 1.0, 0.0);
			else glColor3f(1.0, 0.0, 0.0);

			glBegin(GL_QUADS);
			glVertex3f(x0, 0.02, z0);
			glVertex3f(x1, 0.02, z0);
			glVertex3f(x1, 0.02, z1);
			glVertex3f(x0, 0.02, z1);
			glEnd();
		}
	}
	glEnable(GL_TEXTURE_2D);

	glColor3f(1.0, 1.0, 1.0);
	glEnable(GL_LIGHTING);
}
