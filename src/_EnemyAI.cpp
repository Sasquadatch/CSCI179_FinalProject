#include "_EnemyAI.h"
#include "_Level.h"
#include "_Sounds.h"

//---- shared world ----
_Level* _EnemyAI::lvl = nullptr;
vec3 _EnemyAI::player = {0, 0, 0};
bool _EnemyAI::playerLive = true;
float _EnemyAI::time = 0;
_EnemyAI* _EnemyAI::list[maxAIEnemies];
int _EnemyAI::count = 0;
bool _EnemyAI::noisePending = false;
vec3 _EnemyAI::noisePos = {0, 0, 0};
int _EnemyAI::maxAttackWeight = 3;
int _EnemyAI::hearCells = 12;	//about the next room over
float _EnemyAI::shotTrack = 6.0f;
float _EnemyAI::wakeTrack = 4.0f;

static const float sightRange = 30.0f;	//world units
static const float feelRange = 3.0f;	//notices the player this close at once
static const float wakeRange = 16.0f;	//a spotter wakes enemies this close that can see it (about a room)

static float wrapAng(float a) {	//-PI..PI
	while (a > PI) a -= 2 * PI;
	while (a < -PI) a += 2 * PI;
	return a;
}

static float flatDist(const vec3& a, const vec3& b) {
	float dx = b.x - a.x, dz = b.z - a.z;
	return sqrt(dx * dx + dz * dz);
}

_EnemyAI::_EnemyAI() {
	pos.x = pos.y = pos.z = 0;
	lastKnown = wander = stuckFrom = move = pos;
}

//======== shared world ========

void _EnemyAI::beginFrame(_Level* l, vec3 eye, bool live, float deltaT) {
	lvl = l;
	player = eye;
	playerLive = live;
	time += deltaT;
	count = 0;
}

void _EnemyAI::add(_EnemyAI* ai, vec3& p) {
	if (count >= maxAIEnemies) return;
	ai->pos = p;
	list[count++] = ai;
}

void _EnemyAI::makeNoise(vec3 p) {
	noisePending = true;
	noisePos = p;
}

void _EnemyAI::endRegister() {
	if (!lvl) return;

	//gunshot: everyone within a few cells of walking distance comes to look (through doors, not through thick walls)
	if (noisePending) {
		noisePending = false;
		static int nd[maxH][maxW];
		lvl->distFrom((int)floor(noisePos.x / cellSz), (int)floor(noisePos.z / cellSz), nd);
		for (int i = 0; i < count; i++) {
			_EnemyAI* a = list[i];
			int c = (int)floor(a->pos.x / cellSz), r = (int)floor(a->pos.z / cellSz);
			if (!lvl->cellOpen(c, r)) continue;
			int d = nd[r][c];
			if (d >= 0 && d <= hearCells) a->hunt(shotTrack);	//heard the shot: comes after the player
		}
	}

	//attacker slots: the closest chasers that can see the player may close in, the rest wait on a ring.
	//Holders get a head start so slots don't flicker between two enemies at the same distance
	_EnemyAI* cand[maxAIEnemies];
	float key[maxAIEnemies];
	int n = 0;
	for (int i = 0; i < count; i++) {
		_EnemyAI* a = list[i];
		bool ok = (a->state == CHASE && a->sees && a->backoff <= 0);
		if (!ok) { a->hasSlot = false; continue; }
		float k = flatDist(a->pos, player) - (a->hasSlot ? 1.5f : 0.0f);
		int j = n++;
		while (j > 0 && key[j - 1] > k) { cand[j] = cand[j - 1]; key[j] = key[j - 1]; j--; }	//insertion sort
		cand[j] = a; key[j] = k;
	}
	int budget = maxAttackWeight;
	for (int i = 0; i < n; i++) {
		if (cand[i]->slotWeight <= budget) { cand[i]->hasSlot = true; budget -= cand[i]->slotWeight; }
		else cand[i]->hasSlot = false;
	}
}

//======== one enemy ========

void _EnemyAI::reset(vec3 home) {
	state = IDLE;
	pos = lastKnown = wander = stuckFrom = home;
	move.x = move.y = move.z = 0;
	face = faceGoal = randSec(-PI, PI);
	yawDeg = -face * 180.0f / PI;
	sees = false;
	seeTimer = lostTimer = searchTimer = trackTimer = 0;
	idleTimer = randSec(1.0f, 5.0f);
	searchGoal = false;
	hasSlot = false;
	backoff = 0;
	flankBias = ((rand() % 2) ? 1.0f : -1.0f) * randSec(0.4f, 1.0f) * flankAmt;
	sideDir = (rand() % 2) ? 1.0f : -1.0f;
	sideTimer = randSec(1.0f, 3.0f);
	phase = randSec(0, 6.28f);
	offX = randSec(-1.0f, 1.0f);
	offZ = randSec(-1.0f, 1.0f);
	pathPref = rand() % 4;
	pathLen = pathIdx = 0;
	repathTimer = 0;
	goalC = goalR = -1;
	stuckTimer = sidestep = 0;
	forceRepath = false;
	moving = wantAttack = justSpotted = false;
}

void _EnemyAI::alertTo(vec3 p) {
	if (state == CHASE) return;
	state = INVESTIGATE;
	lastKnown = p;
	searchGoal = false;
	forceRepath = true;
}

void _EnemyAI::hunt(float secs) {
	if (state != CHASE) forceRepath = true;
	state = CHASE;
	lastKnown = player;
	lostTimer = 0;
	searchGoal = false;
	if (trackTimer < secs) trackTimer = secs;
}

void _EnemyAI::onHurt() {
	if (state != CHASE) {	//shot from somewhere it wasn't looking: spin round and wake the room
		face = atan2(player.z - pos.z, player.x - pos.x);
		state = CHASE;
		justSpotted = true;
		for (int i = 0; i < count; i++) {
			_EnemyAI* o = list[i];
			if (o != this && flatDist(pos, o->pos) < wakeRange && lvl && lvl->hasLOS(pos, o->pos)) o->hunt(wakeTrack);
		}
	}
	lastKnown = player;
	lostTimer = 0;
	if (trackTimer < wakeTrack) trackTimer = wakeTrack;
	forceRepath = true;
}

void _EnemyAI::onSwingDone() {
	if (!hitAndRun) return;
	backoff = randSec(0.8f, 1.3f);
	hasSlot = false;
}

void _EnemyAI::think(float deltaT, vec3& p, float speed, float atkDist, bool frozen) {
	pos = p;
	justSpotted = false;
	if (!lvl) { move.x = move.z = 0; moving = wantAttack = false; return; }

	perceive(deltaT);

	if (frozen) {	//flinching: it still sees and remembers, but stands still
		move.x = move.z = 0;
		moving = wantAttack = false;
		yawDeg = -face * 180.0f / PI;
		return;
	}
	steer(deltaT, speed, atkDist);
}

void _EnemyAI::perceive(float deltaT) {
	float dx = player.x - pos.x, dz = player.z - pos.z;
	float d = sqrt(dx * dx + dz * dz);

	bool visible = false;
	if (playerLive && d < sightRange) {
		if (lvl->hasLOS(pos, player)) visible = true;	//any direction: walking into a room gets noticed
	}

	//reaction time: a far, unaware enemy needs a moment to notice; an alert one reacts at once
	if (visible) seeTimer += deltaT;
	else seeTimer = 0;
	float react = (state == CHASE) ? 0.0f : 0.05f + 0.25f * d / sightRange;	//a beat to react, longer when far
	sees = visible && (seeTimer >= react || d < feelRange);

	if (sees) {
		if (state != CHASE) {
			justSpotted = true;
			for (int i = 0; i < count; i++) {	//wake the room
				_EnemyAI* o = list[i];
				if (o != this && flatDist(pos, o->pos) < wakeRange && lvl->hasLOS(pos, o->pos))
					o->hunt(wakeTrack);	//the whole room comes for the player
			}
		}
		state = CHASE;
		lastKnown = player;
		lostTimer = 0;
	}
	else if (state == CHASE) {
		lostTimer += deltaT;
		if (trackTimer > 0) { trackTimer -= deltaT; lostTimer = 0; }	//woken or heard a shot: still knows where the player is
		if (lostTimer < memory && playerLive) lastKnown = player;	//just ducked round a corner: still knows
		else { state = INVESTIGATE; forceRepath = true; searchGoal = false; }	//go to where it last saw the player
	}
}

void _EnemyAI::turnTo(float target, float deltaT) {
	float diff = wrapAng(target - face);
	float step = turnRate * deltaT;
	if (fabs(diff) <= step) face = target;
	else face += (diff > 0) ? step : -step;
	face = wrapAng(face);
}

void _EnemyAI::pickWander() {
	int c = (int)floor(pos.x / cellSz), r = (int)floor(pos.z / cellSz);
	for (int t = 0; t < 12; t++) {
		int nc = c + rand() % 5 - 2, nr = r + rand() % 5 - 2;
		if ((nc == c && nr == r) || !lvl->cellOpen(nc, nr)) continue;
		vec3 w = lvl->cellPos(nc, nr);
		w.x += randSec(-1.0f, 1.0f);
		w.z += randSec(-1.0f, 1.0f);
		if (lvl->isBlocked(w.x, w.z, wallRad)) continue;
		wander = w;
		searchGoal = true;
		forceRepath = true;
		return;
	}
	searchGoal = false;
}

bool _EnemyAI::goalDir(vec3 goal, float& dirX, float& dirZ, bool& arrived) {
	dirX = dirZ = 0;
	arrived = false;
	float gx = goal.x - pos.x, gz = goal.z - pos.z;
	float gd = sqrt(gx * gx + gz * gz);
	if (gd < 0.05f) { arrived = true; return true; }

	//straight line is clear: just go
	if (lvl->clearWalk(pos, goal, wallRad)) {
		dirX = gx / gd; dirZ = gz / gd;
		pathLen = 0;
		return true;
	}

	//otherwise follow the grid path, recomputed now and then (staggered per enemy) or when the goal moves cell
	int gc = (int)floor(goal.x / cellSz), gr = (int)floor(goal.z / cellSz);
	if (forceRepath || repathTimer <= 0 || gc != goalC || gr != goalR || pathIdx >= pathLen) {
		pathLen = lvl->findPath(pos, goal, path, maxAIPath, pathPref);
		pathIdx = 0;
		goalC = gc; goalR = gr;
		repathTimer = randSec(0.35f, 0.6f);
		forceRepath = false;
		for (int i = 0; i < pathLen; i++) {	//own line through each cell, so a group doesn't walk single file
			float qx = path[i].x + offX, qz = path[i].z + offZ;
			if (!lvl->isBlocked(qx, qz, wallRad + 0.1f)) { path[i].x = qx; path[i].z = qz; }
		}
		if (pathLen > 0) path[pathLen - 1] = goal;
	}

	if (pathLen == 0) {
		int c = (int)floor(pos.x / cellSz), r = (int)floor(pos.z / cellSz);
		if (c != gc || r != gr) return false;	//no way there
		dirX = gx / gd; dirZ = gz / gd;	//same cell: the wall slide does the rest
		return true;
	}

	//string pulling: skip ahead to the farthest waypoint it can walk to directly
	int last = (pathIdx + 4 < pathLen - 1) ? pathIdx + 4 : pathLen - 1;
	for (int k = last; k > pathIdx; k--) {
		if (lvl->clearWalk(pos, path[k], wallRad)) { pathIdx = k; break; }
	}
	while (pathIdx < pathLen - 1 && flatDist(pos, path[pathIdx]) < 0.6f) pathIdx++;

	float wx = path[pathIdx].x - pos.x, wz = path[pathIdx].z - pos.z;
	float wd = sqrt(wx * wx + wz * wz);
	if (wd < 0.01f) { arrived = (pathIdx == pathLen - 1); return true; }
	dirX = wx / wd; dirZ = wz / wd;
	return true;
}

void _EnemyAI::steer(float deltaT, float speed, float atkDist) {
	repathTimer -= deltaT;
	if (backoff > 0) backoff -= deltaT;

	float dx = player.x - pos.x, dz = player.z - pos.z;
	float d = sqrt(dx * dx + dz * dz);
	float toX = (d > 0.001f) ? dx / d : 1, toZ = (d > 0.001f) ? dz / d : 0;	//unit vector to the player

	float dirX = 0, dirZ = 0;	//where it wants to go (unit, or 0)
	float spd = speed;
	bool want = false;	//trying to move
	bool facePlayer = false;
	bool arrived = false;
	wantAttack = false;

	switch (state) {
	case IDLE: {
		idleTimer -= deltaT;
		if (idleTimer <= 0) {	//glance around now and then
			faceGoal = wrapAng(face + randSec(-1.6f, 1.6f));
			idleTimer = randSec(2.5f, 6.0f);
		}
		float keep = turnRate;
		turnRate = 1.5f;	//slow, lazy turn
		turnTo(faceGoal, deltaT);
		turnRate = keep;
		move.x = move.z = 0;
		moving = false;
		yawDeg = -face * 180.0f / PI;
		return;
	}

	case CHASE: {
		vec3 target = sees ? player : lastKnown;
		float td = flatDist(pos, target);

		if (sees && d <= atkDist && backoff <= 0) {	//in reach: attack (any enemy the player walks up to)
			wantAttack = true;
			facePlayer = true;
			break;
		}

		if (backoff > 0 && sees) {	//hit and run: back away facing the player
			dirX = -toX; dirZ = -toZ;
			want = true;
			facePlayer = true;
			spd *= 0.8f;
			break;
		}

		if (hasSlot || !sees) {	//go for the player (or where it was a moment ago)
			if (td <= atkDist) break;	//there: wait for it to show
			vec3 goal = target;
			bool rush = charger && d < 8.0f;
			if (sees && d > 5.0f && !rush) {	//swing out to its own side instead of the straight line
				float off = flankBias * fminf(0.35f * d, 4.0f);
				vec3 g = goal;
				g.x += -toZ * off;
				g.z += toX * off;
				if (!lvl->isBlocked(g.x, g.z, wallRad)) goal = g;
			}
			want = goalDir(goal, dirX, dirZ, arrived);
			if (want && sees && weaveAmt > 0 && d > 3.0f) {	//zig-zag
				float w = sin(time * 4.0f + phase) * weaveAmt;
				dirX += -toZ * w;
				dirZ += toX * w;
			}
			break;
		}

		//no slot: wait on a ring around the player
		facePlayer = true;
		if (d > ringDist + 1.0f) {
			vec3 goal = player;
			float off = flankBias * fminf(0.35f * d, 4.0f);
			goal.x += -toZ * off;
			goal.z += toX * off;
			if (lvl->isBlocked(goal.x, goal.z, wallRad)) goal = player;
			want = goalDir(goal, dirX, dirZ, arrived);
			facePlayer = (d < 8.0f);
		}
		else if (ringStrafe) {	//circle sideways, keeping about ringDist away
			sideTimer -= deltaT;
			if (sideTimer <= 0) {
				if (rand() % 3) sideDir = -sideDir;
				sideTimer = randSec(1.2f, 3.0f);
			}
			float tx = -toZ * sideDir, tz = toX * sideDir;
			if (lvl->isBlocked(pos.x + tx * 1.0f, pos.z + tz * 1.0f, wallRad)) { sideDir = -sideDir; tx = -tx; tz = -tz; }
			float radial = (d - ringDist) * 0.6f;	//+ in, - out
			if (radial > 1) radial = 1;
			if (radial < -1) radial = -1;
			dirX = tx + toX * radial;
			dirZ = tz + toZ * radial;
			want = true;
			spd *= 0.45f;
		}
		break;
	}

	case INVESTIGATE: {
		bool ok = goalDir(lastKnown, dirX, dirZ, arrived);
		if (!ok || arrived || flatDist(pos, lastKnown) < 1.2f) {	//nothing here: look around
			state = SEARCH;
			searchTimer = randSec(4.0f, 7.0f);
			searchGoal = false;
			dirX = dirZ = 0;
			break;
		}
		want = true;
		spd *= 0.75f;
		break;
	}

	case SEARCH: {
		searchTimer -= deltaT;
		if (searchTimer <= 0) {	//gives up: stands guard where it is
			state = IDLE;
			faceGoal = face;
			idleTimer = randSec(1.0f, 3.0f);
			break;
		}
		if (!searchGoal || flatDist(pos, wander) < 0.8f) pickWander();
		if (!searchGoal) break;
		if (!goalDir(wander, dirX, dirZ, arrived) || arrived) { searchGoal = false; break; }
		want = true;
		spd *= 0.45f;
		break;
	}
	}

	//---- combine: goal + separation + wall avoidance (+ unstick sidestep) ----
	float len = sqrt(dirX * dirX + dirZ * dirZ);
	if (len > 0.001f) { dirX /= len; dirZ /= len; }
	else want = false;

	if (sidestep > 0) {
		sidestep -= deltaT;
		dirX = stepX; dirZ = stepZ;
		want = true;
	}

	float sx = 0, sz = 0;	//keep personal space before bodies touch
	for (int i = 0; i < count; i++) {
		_EnemyAI* o = list[i];
		if (o == this) continue;
		float ox = pos.x - o->pos.x, oz = pos.z - o->pos.z;
		float r = bodyRad + o->bodyRad + sepExtra;
		float dd = ox * ox + oz * oz;
		if (dd >= r * r) continue;
		dd = sqrt(dd);
		if (dd < 0.001f) { ox = randSec(-1, 1); oz = randSec(-1, 1); dd = 1; }
		float w = (1.0f - dd / r) * 1.6f;
		sx += ox / dd * w;
		sz += oz / dd * w;
	}

	float wx = 0, wz = 0;	//round corners instead of grinding along them
	float probe = wallRad + 0.5f;
	if (lvl->isWall(pos.x + probe, pos.z)) wx -= 1;
	if (lvl->isWall(pos.x - probe, pos.z)) wx += 1;
	if (lvl->isWall(pos.x, pos.z + probe)) wz -= 1;
	if (lvl->isWall(pos.x, pos.z - probe)) wz += 1;

	float mx, mz, mlen;
	if (wantAttack) {	//in melee: only a gentle drift apart, so attackers spread round the player
		mx = sx * 0.3f; mz = sz * 0.3f;
		mlen = sqrt(mx * mx + mz * mz);
		if (mlen > 0.3f) { mx *= 0.3f / mlen; mz *= 0.3f / mlen; }
	}
	else if (want) {
		mx = dirX + sx + wx * 0.5f;
		mz = dirZ + sz + wz * 0.5f;
		mlen = sqrt(mx * mx + mz * mz);
		if (mlen > 0.001f) { mx /= mlen; mz /= mlen; }
	}
	else {	//standing: only drift out of a crowd
		mx = sx; mz = sz;
		mlen = sqrt(mx * mx + mz * mz);
		if (mlen > 0.6f) { mx *= 0.6f / mlen; mz *= 0.6f / mlen; }
	}
	move.x = mx * spd * deltaT;
	move.z = mz * spd * deltaT;
	float moved = sqrt(mx * mx + mz * mz) * spd;
	moving = moved > 0.4f;

	//---- stuck check: barely moved while trying to: new path and a sideways step ----
	if (want && sidestep <= 0) {
		stuckTimer += deltaT;
		if (stuckTimer >= 0.6f) {
			if (flatDist(pos, stuckFrom) < spd * 0.6f * 0.25f) {
				forceRepath = true;
				sidestep = 0.35f;
				float s = (rand() % 2) ? 1.0f : -1.0f;
				stepX = -dirZ * s; stepZ = dirX * s;
			}
			stuckTimer = 0;
			stuckFrom = pos;
		}
	}
	else if (!want) {
		stuckTimer = 0;
		stuckFrom = pos;
	}

	//---- facing ----
	if (facePlayer && d > 0.01f && sees) turnTo(atan2(dz, dx), deltaT);
	else if (moving) turnTo(atan2(mz, mx), deltaT);
	else if (state == CHASE && sees) turnTo(atan2(dz, dx), deltaT);
	yawDeg = -face * 180.0f / PI;
}
