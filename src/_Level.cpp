#include "_Level.h"
#include<string>

const char* lvlFile[numLvls] = {"lvl/level1.txt", "lvl/level2.txt", "lvl/level3.txt",
	"lvl/level4.txt", "lvl/level5.txt", "lvl/level6.txt"};
const char* wallFile[numLvls] = {"img/lvl/wall1.jpg", "img/lvl/wall2.jpg", "img/lvl/wall3.jpg",	//brick, metal, rock
	"img/lvl/wall4.jpg", "img/lvl/wall5.jpg", "img/lvl/wall6.jpg"};	//sci-fi panels, dark slate marble, obsidian
const char* floorFile[numLvls] = {"img/lvl/floor1.jpg", "img/lvl/floor2.jpg", "img/lvl/floor3.jpg",	//stone slabs, concrete tiles, dark brick
	"img/lvl/floor4.jpg", "img/lvl/floor5.jpg", "img/lvl/floor6.jpg"};	//studded metal, dark porcelain tiles, lava
const char* roofFile[numLvls] = {"img/lvl/roof1.jpg", "img/lvl/roof2.jpg", "img/lvl/roof3.jpg",	//wood logs, riveted metal, concrete planks
	"img/lvl/roof4.jpg", "img/lvl/roof5.jpg", "img/lvl/roof6.jpg"};	//riveted metal, dark stone, obsidian slabs
const float lvlTint[numLvls][3] = {
	{1.0, 1.0, 1.0},
	{0.7, 0.8, 1.0},	//cold blue
	{1.0, 0.7, 0.6},	//hot red
	{0.85, 1.0, 0.9},	//cold green
	{1.0, 1.0, 1.0},
	{1.0, 0.75, 0.7}	//red, lighter than level 3: the obsidian walls are already dark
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
	btnOffTex.loadTex("img/lvl/switchoff.png");
	btnOnTex.loadTex("img/lvl/switchon.png");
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
	tpCharge = 0;

	if (!readMap(lvlFile[n])) {	//keep running on a small room
		MessageBox(NULL, lvlFile[n], "LEVEL LOADER ERROR", MB_OK | MB_ICONSTOP | MB_TOPMOST | MB_SETFOREGROUND);
		mapW = 5;
		mapH = 5;
		for (int r = 0; r < mapH; r++) {
			for (int c = 0; c <= mapW; c++) map[r][c] = fallbackMap[r][c];
		}
	}

	chkLvl();
	findBtn();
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

bool _Level::clearWalk(vec3 a, vec3 b, float r) {	//like hasLOS, but the whole body has to fit along the line
	float dx = b.x - a.x;
	float dz = b.z - a.z;
	float len = sqrt(dx * dx + dz * dz);
	int steps = (int)(len / 0.25) + 1;

	for (int i = 1; i <= steps; i++) {
		float t = (float)i / steps;
		if (isBlocked(a.x + dx * t, a.z + dz * t, r)) return false;
	}
	return true;
}

bool _Level::cellOpen(int c, int r) {
	return (c >= 0 && c < mapW && r >= 0 && r < mapH && map[r][c] != '#');
}

void _Level::distFrom(int c0, int r0, int d[maxH][maxW]) {	//same BFS as floodFill, into any array
	static int qc[maxW * maxH], qr[maxW * maxH];
	const int dc[4] = {1, -1, 0, 0};
	const int dr[4] = {0, 0, 1, -1};

	for (int r = 0; r < maxH; r++) {
		for (int c = 0; c < maxW; c++) d[r][c] = -1;
	}
	if (!cellOpen(c0, r0)) return;

	int head = 0, tail = 0;
	d[r0][c0] = 0;
	qc[tail] = c0; qr[tail] = r0; tail++;

	while (head < tail) {
		int c = qc[head], r = qr[head];
		head++;

		for (int k = 0; k < 4; k++) {
			int nc = c + dc[k], nr = r + dr[k];
			if (!cellOpen(nc, nr) || d[nr][nc] != -1) continue;

			d[nr][nc] = d[r][c] + 1;
			qc[tail] = nc; qr[tail] = nr; tail++;
		}
	}
}

int _Level::findPath(vec3 from, vec3 to, vec3* out, int maxPts, int pref) {
	//BFS out from the goal, then walk downhill from the start: every step lands one cell closer.
	//pref picks which of several equally short steps to take first, so enemies don't all share one route
	static int d[maxH][maxW];
	const int dc[4] = {1, 0, -1, 0};
	const int dr[4] = {0, 1, 0, -1};

	int sc = (int)floor(from.x / cellSz), sr = (int)floor(from.z / cellSz);
	int gc = (int)floor(to.x / cellSz), gr = (int)floor(to.z / cellSz);
	if (!cellOpen(gc, gr) || !cellOpen(sc, sr)) return 0;

	distFrom(gc, gr, d);
	if (d[sr][sc] < 0) return 0;	//can't get there from here

	int n = 0, c = sc, r = sr;
	while (d[r][c] > 0 && n < maxPts) {
		for (int k = 0; k < 4; k++) {
			int kk = (pref + k) & 3;
			int nc = c + dc[kk], nr = r + dr[kk];
			if (cellOpen(nc, nr) && d[nr][nc] == d[r][c] - 1) { c = nc; r = nr; break; }
		}
		out[n++] = cellPos(c, r);
	}
	return n;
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

			if (tpCharge > 0) {	//teleporting: pulse toward cyan, faster as it charges
				float p = 0.5 + 0.5 * sin(tpCharge * tpCharge * 40.0);
				glColor3f(0.0, 0.5 + 0.5 * p, p);
			}
			else if (exitOpen) glColor3f(0.0, 1.0, 0.0);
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

	drawBtn();

	glColor3f(1.0, 1.0, 1.0);
	glEnable(GL_LIGHTING);
}

void _Level::findBtn() {	//first wall found next to X: north, south, west, east
	const int dc[4] = {0, 0, -1, 1};
	const int dr[4] = {-1, 1, 0, 0};
	hasBtn = false;

	for (int r = 0; r < mapH && !hasBtn; r++) {
		for (int c = 0; c < mapW && !hasBtn; c++) {
			if (map[r][c] != 'X') continue;

			for (int k = 0; k < 4; k++) {
				int wc = c + dc[k], wr = r + dr[k];
				if (wc < 0 || wc >= mapW || wr < 0 || wr >= mapH || map[wr][wc] != '#') continue;

				vec3 p = cellPos(c, r);	//exit cell center, moved to the shared edge
				btnNrm.x = (float)-dc[k];
				btnNrm.y = 0;
				btnNrm.z = (float)-dr[k];
				btnPos.x = p.x - btnNrm.x * (cellSz / 2.0 - 0.02);	//just off the wall so it doesn't z-fight
				btnPos.y = btnY;
				btnPos.z = p.z - btnNrm.z * (cellSz / 2.0 - 0.02);
				hasBtn = true;
				break;
			}
			if (!hasBtn) cout << "Level " << lvlNum + 1 << ": no wall next to the exit, no button placed" << endl;
		}
	}
}

void _Level::drawBtn() {
	if (!hasBtn) return;

	//right of a viewer facing the wall: (-nrm) x up
	float rx = btnNrm.z * btnW / 2.0;
	float rz = -btnNrm.x * btnW / 2.0;
	float y0 = btnPos.y - btnH / 2.0, y1 = btnPos.y + btnH / 2.0;

	if (tpCharge > 0) btnOnTex.texBind();
	else btnOffTex.texBind();
	glColor3f(1.0, 1.0, 1.0);
	glBegin(GL_QUADS);	//v = 1 at the bottom, same as the walls
	glTexCoord2f(0, 1); glVertex3f(btnPos.x - rx, y0, btnPos.z - rz);
	glTexCoord2f(1, 1); glVertex3f(btnPos.x + rx, y0, btnPos.z + rz);
	glTexCoord2f(1, 0); glVertex3f(btnPos.x + rx, y1, btnPos.z + rz);
	glTexCoord2f(0, 0); glVertex3f(btnPos.x - rx, y1, btnPos.z - rz);
	glEnd();
}

bool _Level::onExit(float x, float z) {
	return (cellAt(x, z) == 'X');
}

bool _Level::facingBtn(vec3 eye, vec3 look) {	//look direction within about 60 degrees of the wall
	if (!hasBtn) return false;
	float dx = look.x - eye.x;
	float dz = look.z - eye.z;
	float len = sqrt(dx * dx + dz * dz);
	if (len < 0.001) return false;	//looking straight up or down
	return ((-dx * btnNrm.x - dz * btnNrm.z) / len > 0.5);
}
