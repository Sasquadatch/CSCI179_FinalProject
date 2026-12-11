
#pragma once
#include <_Common.h>
#include <_TexLdr.h>
#include <_Anim3D.h>
#include <_EnemyAI.h>
#include <string>

class _enemyFast
{
public:
    _enemyFast();
    ~_enemyFast();

    void initEnms(const char*, const char*);
    void update(float, vec3&, vec3&, float);
    void drawEnms(float);

    void takeHit(int dmg);

    // 3D model 
    void initModel(const char* dir);
    void resetModel();

    _Anim3D body;
    _Anim3D die1, die1Guns;
    _Anim3D die2, die2Guns;

    _TexLdr skin, deathSkin;

    bool use3D = false;
    bool dying = false;
    int deathPart = 0;

    bool attacking = false;	//close to the player: claw swings
    float attackTime = 0;	//seconds into the current swing + rest (the attack clock)
    float atkFps = 10.0f;	//attack animation speed (frames 6-10, the mod's IMAT A-E)
    int atkFrames = 5;	//frames in one swing
    int atkHitFrame = 3;	//frame the claw lands on (IMAT D, frame 9)
    float atkRest = 0.4f;	//seconds in the stand pose between swings (swing + rest = 0.9 s)
    float attackRange = 1.5f;	//runs up to this distance, then swings (bodies touch at 0.9: bodyRad + player radius)
    float attackSlack = 0.5f;	//keeps swinging, and still hits, until the player is this much further away
    bool landedHit = false;	//true for the one update a swing lands (_Scene applies the damage)
    bool wasSwing = false;	//swing frames showing last draw: a new swing restarts the animation
    bool wasPain = false;	//pain frames showing last draw: blend in and out of them
    float painTimer = 0;

    float yaw = 0;

    // Smaller 3D model
    float mdlHeight = 2.8f;

    // Sounds 
    const char* takeSound(bool& idle);
    void resetSounds();
    void updateSounds(float, bool);

    const char* sndOut = nullptr;
    bool sndIdle = false;

    float idleSndTimer = 0;	//counts down to the next growl while it isn't attacking

    int lastPainSnd = -1;
    int lastIdleSnd = -1;
    int lastAtkSnd = -1;

    _TexLdr myTex[2];

    enum enemyState { IDLE, RUNL, RUNR };

    _EnemyAI ai;	//perception, path finding and positioning (where to go, when it may swing)
    bool moving = false;	//walking this frame (walk vs stand animation)

    vec3 pos;
    vec3 siz;

    // Collision (smaller than Mancubus)
    float texV = 32.0f / 48.0f;
    float hitRad = 0.55f;
    float hitH = 2.8f;
    float wallRad = 0.5f;
    float bodyRad = 0.5f;

    bool active = false;
    int actionTrigger = IDLE;

    // Animation
    int currentFrame = 0;
    float animTimer = 0.0f;
    float animSpeed = 0.15f;

    // Movement
    float moveSpeed = 4.0f;

    // Health
    int health = 50;
    int maxHealth = 50;

    // Attack damage
    int attackDamage = 20;

    // Respawn
    float respawnTimer = 0.0f;
};
