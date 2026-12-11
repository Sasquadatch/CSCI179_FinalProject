
#pragma once
#include <_Common.h>
#include <_TexLdr.h>
#include <_Anim3D.h>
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

    bool attacking = false;
    float attackTime = 0;
    bool wasPain = false;
    float painTimer = 0;

    float yaw = 0;

    // Smaller 3D model
    float mdlHeight = 1.8f;

    // Sounds 
    const char* takeSound(bool& idle);
    void resetSounds();
    void updateSounds(float, bool);

    const char* sndOut = nullptr;
    bool sndIdle = false;

    float idleSndTimer = 0;
    float attackSndTimer = 0;

    bool wasAttacking = false;

    int lastIdleSnd = -1;
    int lastAtkSnd = -1;

    _TexLdr myTex[2];

    enum enemyState { IDLE, RUNL, RUNR };

    vec3 pos;
    vec3 siz;

    // Collision (smaller than Mancubus)
    float texV = 32.0f / 48.0f;
    float hitRad = 0.55f;
    float hitH = 1.8f;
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
    int health = 25;
    int maxHealth = 25;

    // Attack damage
    int attackDamage = 20;

    // Attack distance
    float attackDistance = 1.5f;

    // Respawn
    float respawnTimer = 0.0f;
};
