# Wiring the 3D enemy models into the game

This guide is for adding the 3D models to the two existing enemies:

| Enemy | Class | Map cells | Behaviour | New model |
|---|---|---|---|---|
| Standard | `_Enemy` | `g`, `s` | Fast chaser, dies in one hit | **Pinky Demon** |
| Slow | `_enemySlow` | `b` | Slow, takes 3 hits, big | **Mancubus** |

(The Imp is saved for the planned new enemy, so it isn't covered here.)

Every code block below was compiled against the current `_Enemy` and `_enemySlow` files. Apply the changes in order. Each section says exactly where its code goes. Changes are additive: both classes keep their sprite code and only switch to the model after `initModel` runs, so the game keeps working between steps.

---

## 1. What's already in place

**Model loading.** `_Anim3D::modelInit(file, texID)` loads `.md2`/`.md3` files with all their animation frames (`inc/_Md2.h`, `src/_Md2.cpp`). A file is parsed once and shared, so 12 enemies loading the same file cost one load. The calls used below are:

| Call | What it does |
|---|---|
| `modelInit(file, tex)` | Load a model and give it a texture |
| `modelInit(otherAnim3D)` | Share an already-loaded model, with its own playback |
| `setSequence("run", loop, fps)` | Play the frames named `run1`, `run2`, … (returns `false` if not found) |
| `setRange(first, last, loop, fps)` | Play frames by number. Restarts only when the range changes, so it's safe to call every frame |
| `setFrame(n)` | Hold one frame |
| `resetAnim()`, `isFinished()` | Restart; check whether a non-looping range has reached its last frame |
| `setHeight(h)`, `setScale(s)`, `modelHeight()`, `minY()` | Size the model. Models stand with their feet at the origin |
| `setTexture(tex)` | Swap the skin without reloading the model |
| `display(deltaT)` | Advance the animation and draw at the current matrix |

**Textures.** `_TexLdr::loadTex` loads `.png`/`.jpg`. If a file is missing it tries the same name with another extension, and if that fails too it shows a magenta texture.

**Assets** (already copied, tracked in git):

`mdl/Demon/`

| File | Frames |
|---|---|
| `Demon.md2` + `Skindemon.png` | `idle` 0–1, `run` 2–11, `pain` 12–13, `bite` 14–18 |
| `Demondie.md2` + `Skindemondie.png` | `die` 0–5 |

`mdl/Mancubus/`

| File | Frames |
|---|---|
| `Manc.md2` + `Manc.png` | `walk` 0–5, `attack` 6–8, `pain` 9 |
| `Mancfire.png`, `Mancfire2.png` | Glowing skins the mod uses on attack frames 7 and 8 |
| `Mancdeath_2.md2` + `mancDIE0.png`, with `Mancdeath_2_guns.md2` + `Manc.png` | Death part 1: frames 4–7 (frames 0–3 are unused) |
| `Mancdeath_4.md2` + `mancDIE2.png`, with `Mancdeath_4_guns.md2` + `Manc.png` | Death part 2: frames 0–6. The guns file has a single frame |

The Mancubus death comes in two parts. Each part is a body file plus an arm-cannon file, drawn together at the same scale and frame. This is how the original mod defines it (`_MODELDEF_Definitions/MODELDEF.Monsters.txt`, `NewFatso`).

No new `.cpp`/`.h` files are needed for this, so the `.vcxproj` doesn't change.

## 2. Facing and size

- **Facing:** both models face **+X**. To turn one toward the player, rotate about Y by `yaw = atan2(-dz, dx) * 180 / PI`, where `dx`, `dz` point from the enemy to the player. This is the code below.
- **Size:** in model units the Demon is about 158 tall (and about 123 long and 122 wide), and the Mancubus about 61 tall (about 60 × 58 including its cannons). The code scales them to the old sprites' sizes:

| | Height | Set by | Bullet hit size |
|---|---|---|---|
| Demon | 2 units | `setHeight(1.0f)` × `siz` 2 | `_Scene`'s 0.8 sphere at mid-height still fits (the body is about 1.6 long) |
| Mancubus | 3 units | `mdlHeight = 3.0f` | Change `hitRad` 0.7 → **1.1**, `hitH` 2.8 → **2.9** and `wallRad` 0.7 → **1.0** (step 4.3) |

These numbers come from the models' measured bounds. Preview renders confirmed that the skins map correctly, that both models face +X, and that the Mancubus death parts line up with their cannons.

---

## 3. Standard enemy → Pinky Demon (`_Enemy`)

### 3.1 `inc/_Enemy.h`
Add these members after `void drawEnms(float);	//timer`:

```cpp
	//3D model (Pinky Demon)
	void initModel(const char* mdl, const char* skin, const char* dieMdl, const char* dieSkin);
	void setState(int s);	//change state and restart its animation
	void kill();	//start the death animation
	bool use3D = false;	//true after initModel: draw the model instead of the sprite
	bool dying = false;	//dead but still drawn (death animation, then the corpse)
	float yaw = 0;	//degrees about Y, the model faces +X at 0
```

### 3.2 `src/_Enemy.cpp`: new functions
Add these above `_Enemy::update`:

```cpp
void _Enemy::initModel(const char* mdl, const char* skin, const char* dieMdl, const char* dieSkin) {
	//living model: one file shared by the IDLE, RUNL, RUNR and ATTACK slots (parsed once for every enemy)
	myTex[IDLE].loadTex(skin);
	Enms[IDLE].modelInit(mdl, myTex[IDLE].tex);
	for (int s = RUNL; s <= ATTACK; s++) Enms[s].modelInit(Enms[IDLE]);

	//frame names from Monsters/Demon_Pinky/ANIMATIONS.txt
	Enms[IDLE].setSequence("idle", true, 4);	//frames 0-1
	Enms[RUNL].setSequence("run", true, 12);	//frames 2-11
	Enms[RUNR].setSequence("run", true, 12);
	Enms[ATTACK].setSequence("bite", true, 10);	//frames 14-18
	for (int s = IDLE; s <= ATTACK; s++) Enms[s].setHeight(1.0f);	//1 unit tall, siz scales it

	//death: its own file and skin, plays once and holds the last frame
	myTex[DIE].loadTex(dieSkin);
	Enms[DIE].modelInit(dieMdl, myTex[DIE].tex);
	Enms[DIE].setRange(0, Enms[DIE].frameCount() - 1, false, 10);
	float h = Enms[IDLE].modelHeight();
	if (h > 0) Enms[DIE].setScale(1.0f / h);	//same scale as the living model (the death pose is lower)

	use3D = true;
}

void _Enemy::setState(int s) {
	if (s == actionTrigger) return;
	actionTrigger = s;
	Enms[s].resetAnim();
}

void _Enemy::kill() {
	active = false;
	dying = true;
	setState(DIE);
}
```

### 3.3 `src/_Enemy.cpp`: `update`
Three edits inside `_Enemy::update`:

1. After `float stopDistance = 2.5f;` add:
```cpp
    yaw = atan2(-dz, dx) * 180.0f / PI;	//model faces +X: turn it toward the player
```
2. Replace the `if (dx < 0) actionTrigger = RUNL; else actionTrigger = RUNR;` block with:
```cpp
        setState(dx < 0 ? RUNL : RUNR);
```
3. In the `else` branch, replace `actionTrigger = IDLE;` with:
```cpp
        setState(use3D ? ATTACK : IDLE);	//3D: bite at the player
```

The sprite frame code (`currentFrame`, `animTimer`) can stay; the 3D branch ignores it. Always change state with `setState` rather than assigning `actionTrigger`, so the animation restarts on each change.

Optional: the Demon stops 2.5 units away (`stopDistance`), which is a little far for a bite. 1.6–1.8 looks better, but it changes gameplay, so try it in game.

### 3.4 `src/_Enemy.cpp`: `drawEnms`
Put this at the very top of `_Enemy::drawEnms`, before `if (!active) return;`:

```cpp
    if (use3D) {
        if (!active && !dying) return;

        glPushMatrix();
        glTranslatef(pos.x, pos.y, pos.z);
        glRotatef(yaw, 0, 1, 0);
        glScalef(siz.x, siz.y, siz.z);
        glColor4f(1, 1, 1, 1);	//GL_COLOR_MATERIAL is on: a leftover color would tint the model
        Enms[actionTrigger].display(deltaT);
        glPopMatrix();
        return;
    }

```

### 3.5 `src/_Scene.cpp`

**`initGL()`:** in the enemy loop, replace the `myEnms[i].initEnms(...)` call (the three `img/StandardEnemy/IMP-*.png` paths) and the `siz` lines with:

```cpp
        myEnms[i].initModel("mdl/Demon/Demon.md2", "mdl/Demon/Skindemon.png",
                            "mdl/Demon/Demondie.md2", "mdl/Demon/Skindemondie.png");

        myEnms[i].active = true;

        myEnms[i].siz.x = 2.0f;    //uniform: the model is 1 unit tall, so this makes it 2
        myEnms[i].siz.y = 2.0f;
        myEnms[i].siz.z = 2.0f;
```

**`updateGame()`**, in the bullet loop marked `//enemy hits (sprite enemies until milestone 4)`: replace `myEnms[j].active = false;` with:

```cpp
                    myEnms[j].kill();    //death animation; still counts as dead (active = false)
```

**`loadLevel()`**, in the `for (int i = 0; i < numEnms; i++)` reset loop: replace `myEnms[i].actionTrigger = _Enemy::RUNL;` with:

```cpp
        myEnms[i].dying = false;    //no corpses carried into the next level
        myEnms[i].setState(_Enemy::RUNL);
```

`enemiesLeft()`, the keycard drop, `lastKill` and the score all keep working, because `kill()` still sets `active = false`. The body stays on the floor, holding its last death frame, until the next level loads. To remove it after the animation instead, add `if (dying && Enms[DIE].isFinished()) dying = false;` at the end of the 3D branch in `drawEnms`.

---

## 4. Slow enemy → Mancubus (`_enemySlow`)

### 4.1 `inc/_enemySlow.h`
Add the includes under `#include <_TexLdr.h>`:

```cpp
#include <_Anim3D.h>
#include <string>
```

Add these members after `void takeHit();`:

```cpp
	//3D model (Mancubus)
	void initModel(const char* dir);	//folder with the Mancubus files, e.g. "mdl/Mancubus/"
	void resetModel();	//alive again (new level)
	_Anim3D body;	//Manc.md2: walk 0-5, attack 6-8, pain 9
	_Anim3D die1, die1Guns;	//death part 1: Mancdeath_2 (+ arm cannons), frames 4-7
	_Anim3D die2, die2Guns;	//death part 2: Mancdeath_4 frames 0-6 (+ arm cannons, 1 frame)
	_TexLdr skin, fireSkin, fireSkin2, die1Skin, die2Skin;
	bool use3D = false;	//true after initModel: draw the model instead of the sprite
	bool dying = false;	//dead but still drawn (death animation, then the corpse)
	int deathPart = 0;	//1 or 2 while dying
	bool attacking = false;	//close to the player: attack frames
	float attackTime = 0;	//seconds into the attack loop, picks the glowing skin
	float painTimer = 0;	//> 0: pain frame after a hit
	float yaw = 0;	//degrees about Y, the model faces +X at 0
	float mdlHeight = 3.0f;	//world units, about the old sprite
```

### 4.2 `src/_enemySlow.cpp`: new functions
Add these above `_enemySlow::update`:

```cpp
void _enemySlow::initModel(const char* dir)
{
	std::string d(dir);
	skin.loadTex((d + "Manc.png").c_str());
	fireSkin.loadTex((d + "Mancfire.png").c_str());	//attack frames 7 and 8 glow (mod's MODELDEF)
	fireSkin2.loadTex((d + "Mancfire2.png").c_str());
	die1Skin.loadTex((d + "mancDIE0.png").c_str());
	die2Skin.loadTex((d + "mancDIE2.png").c_str());

	body.modelInit((d + "Manc.md2").c_str(), skin.tex);
	die1.modelInit((d + "Mancdeath_2.md2").c_str(), die1Skin.tex);
	die1Guns.modelInit((d + "Mancdeath_2_guns.md2").c_str(), skin.tex);	//cannons keep the normal skin
	die2.modelInit((d + "Mancdeath_4.md2").c_str(), die2Skin.tex);
	die2Guns.modelInit((d + "Mancdeath_4_guns.md2").c_str(), skin.tex);

	//every part at the same scale, so the death parts line up with the living body
	float h = body.modelHeight();
	float s = (h > 0) ? mdlHeight / h : 1.0f;
	body.setScale(s);
	die1.setScale(s); die1Guns.setScale(s);
	die2.setScale(s); die2Guns.setScale(s);

	//death frame numbers from the mod (the files' frame names aren't usable)
	die1.setRange(4, 7, false, 8);
	die1Guns.setRange(4, 7, false, 8);
	die2.setRange(0, 6, false, 8);
	die2Guns.setFrame(0);

	body.setSequence("walk", true, 6);
	use3D = true;
}

void _enemySlow::resetModel()
{
	dying = false;
	deathPart = 0;
	attacking = false;
	attackTime = 0;
	painTimer = 0;
	if (use3D) {
		body.setTexture(skin.tex);
		body.setSequence("walk", true, 6);
	}
}
```

### 4.3 `src/_enemySlow.cpp`: `update`, `takeHit`, `drawEnms`

**`update`:** after `float stopDistance = 2.5f;` add:

```cpp
	yaw = atan2(-dz, dx) * 180.0f / PI;	//model faces +X: turn it toward the player
	if (painTimer > 0) painTimer -= deltaT;
	attacking = (distance <= stopDistance);
	if (attacking) attackTime += deltaT;
	else attackTime = 0;
```

**`takeHit`:** replace everything from `health--;` to the end of the function with:

```cpp
	health--;

	if (health <= 0) {
		active = false;
		respawnTimer = 2.0f;

		if (use3D) {	//death animation, then the corpse stays
			dying = true;
			deathPart = 1;
			die1.resetAnim();
			die1Guns.resetAnim();
		}
	}
	else painTimer = 0.25f;	//flinch
}
```

**`drawEnms`:** change the signature from `void _enemySlow::drawEnms(float)` to `void _enemySlow::drawEnms(float deltaT)`, and put this at the top of the function body, before `if (!active) return;`:

```cpp
    if (use3D) {
        if (!active && !dying) return;

        glPushMatrix();
        glTranslatef(pos.x, pos.y, pos.z);
        glRotatef(yaw, 0, 1, 0);
        glColor4f(1, 1, 1, 1);	//GL_COLOR_MATERIAL is on: a leftover color would tint the model

        if (dying) {	//part 1 plays once, then part 2 plays once and holds as the corpse
            if (deathPart == 1) {
                die1.display(deltaT);
                die1Guns.display(deltaT);
                if (die1.isFinished()) {
                    deathPart = 2;
                    die2.resetAnim();
                }
            }
            else {
                die2.display(deltaT);
                die2Guns.display(deltaT);
            }
        }
        else {
            if (painTimer > 0) body.setFrame(9);	//pain
            else if (attacking) body.setSequence("attack", true, 6);	//frames 6-8
            else body.setSequence("walk", true, 6);	//frames 0-5

            //attack: frames 7 and 8 use the glowing skins (the setRange calls above only restart on a change)
            int f = attacking && painTimer <= 0 ? (int)(attackTime * 6) % 3 : 0;
            body.setTexture(f == 1 ? fireSkin.tex : f == 2 ? fireSkin2.tex : skin.tex);
            body.display(deltaT);
        }

        glPopMatrix();
        return;
    }

```

How it plays:
- **Moving:** walks (frames 0–5).
- **Within 2.5 units:** attack loop (6–8), with the glowing `Mancfire` skins on frames 7 and 8, as in the mod.
- **Hit but alive:** pain frame (9) for 0.25 s.
- **Killed:** death part 1 plays once, then part 2 plays once and holds as the corpse. Each part's arm cannons are drawn with it.

**Hit and wall sizes:** in `inc/_enemySlow.h` change:

```cpp
	float hitRad = 1.1f;	//body half width for bullets (Mancubus body, about 23 model units)
	float hitH = 2.9f;	//body height for bullets
	float wallRad = 1.0f;	//wall collision radius (corridors are 4 units wide)
```

### 4.4 `src/_Scene.cpp`

**`initGL()`:** in the slow-enemy loop, replace the `myEnmsSlow[i].initEnms(...)` call (the two `img/SlowEnemy/CyberSkull-*.png` paths) with the line below. The `siz` lines can stay; the 3D branch doesn't use them.

```cpp
        myEnmsSlow[i].initModel("mdl/Mancubus/");
```

**`loadLevel()`**, in the `for (int i = 0; i < numEnemySlow; i++)` reset loop, add:

```cpp
        myEnmsSlow[i].resetModel();    //alive again: no corpse, walking
```

Nothing else in `_Scene` changes: the bullet loop already calls `takeHit()`, and `enemiesLeft()` uses `active`.

---

## 5. Testing checklist

Build, then check:
- [ ] Demons are red and Mancubi tan. A **magenta** model means a texture path is wrong; the console prints which one.
- [ ] Both face you as they come toward you. If one walks sideways or backwards, add 90 or 180 to its `yaw`.
- [ ] Feet are on the floor. The Mancubus's feet are about 0.1 below the origin, which isn't noticeable.
- [ ] The Demon runs (legs moving) and bites when it reaches you. One shot kills it, it plays its death and the body stays.
- [ ] The Mancubus walks, does its glowing attack when close, flinches on the first two hits, and on the third plays a two-part death without the cannons popping between parts.
- [ ] Shots that visibly hit a Mancubus register, and shots past its sides don't. Adjust `hitRad`/`hitH` if needed.
- [ ] The Mancubus doesn't push into walls. Adjust `wallRad` if needed.
- [ ] Killing every enemy still drops the keycard, and a new level clears the corpses.

**Troubleshooting:**

| Problem | Cause / fix |
|---|---|
| Model invisible, console says `Error loading model` | Wrong path, or `mdl/Demon` / `mdl/Mancubus` missing from your checkout |
| Console says `Animation "…" not found` | A frame-name typo in `setSequence`; the names are in §1 |
| Very dark model | `glColor4f(1,1,1,1)` is missing before `display` |
| Huge or tiny model | Demon: `siz` must be uniform (2, 2, 2). Mancubus: `mdlHeight` |
| Animation frozen on one frame | `actionTrigger` was assigned directly instead of through `setState` (Demon) |
