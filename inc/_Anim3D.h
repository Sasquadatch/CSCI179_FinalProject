#pragma once

#include <_Common.h>
#include <cctype>
#include <unordered_map>
#include <vector>
#include <assimp/cimport.h>
#include <assimp/scene.h>
#include <assimp/postprocess.h>
#include <_TexLdr.h>
#include <_Md2.h>
#include <algorithm>
#include <memory>
#include <string>

#ifndef max
#define max(a,b) (((a) > (b)) ? (a) : (b))
#endif
#ifndef min
#define min(a,b) (((a) < (b)) ? (a) : (b))
#endif

// Structure to track VBO IDs for each loaded mesh
struct MeshVBO {
    unsigned int vboVertices;
    unsigned int vboNormals;
    unsigned int vboTexCoords;
    unsigned int eboIndices;
    unsigned int numIndices;
    bool hasTexCoords;
    bool hasNormals;
};

class _Anim3D
{
public:
    _Anim3D();
    ~_Anim3D();

    void modelInit(const char* fileName, GLuint ID);
    void modelInit(const _Anim3D& source);  // reuse a model already loaded by another _Anim3D
    void evaluateBones(const aiAnimation* anim, const aiNode* nd, const aiMatrix4x4& parentTransform);
    void recursive_render(const aiScene* sc, const aiNode* nd, int specificFrame = -1);
    void display(float deltaT);

    // --- Keyframe (.md2 / .md3) playback. modelInit picks this path from the file extension. ---
    // Assimp is still used for every other format; these calls do nothing for Assimp models.
    void setRange(int first, int last, bool loop = true, float fps = 8.0f, bool pingPong = false);   //frames to play; restarts only if the range changed. pingPong: first..last..first
    bool setSequence(const char* namePrefix, bool loop = true, float fps = 8.0f, bool pingPong = false);   //by frame name, e.g. "walk"; false if not found
    void blendFrom(const _Anim3D& src, float seconds);  //ease from the last pose src drew into this animation over the given time
    void setFrame(int frame);           //hold one frame
    void resetAnim();                   //back to the first frame of the range
    bool isFinished() const;            //non-looping range has reached its last frame
    int  frameCount() const;            //frames in the file (0 for Assimp models)
    bool isKeyframe() const { return md2 != nullptr; }

    void setScale(float s);                         //uniform world scale (default 1/45: the Imp is about 2 units tall)
    void setScale3(float x, float y, float z);      //per-axis, game axes (y = up)
    void setHeight(float worldHeight);              //scale so frame 0 is this tall
    float modelHeight() const;                      //frame 0 height in file units (0 if none)
    float minY() const;                             //lowest point of frame 0 after scaling (translate by -minY() to stand it on the floor)
    void setTexture(GLuint id) { texID = id; }      //swap skin (e.g. a death skin) without reloading

    GLuint texID;
    std::shared_ptr<Md2Model> md2;      //shared, CPU-only frame data (null for Assimp models)

private:
    const aiScene* scene;
    bool ownsScene;     // true only for the _Anim3D that actually loaded the file
    _TexLdr* myTex;

    float timer;
    float angle;

    float currentAnimTime;
    int currentAnimIndex;

    // Stores the current frame's global transformation for each bone
    std::unordered_map<std::string, aiMatrix4x4> boneTransforms;
    aiVector3D modelCenter;
    float modelScale;

    // VBO storage mapped 1:1 with scene->mMeshes
    std::vector<MeshVBO> meshVBOs;

    // Keyframe playback state (per instance)
    void displayKeyframe(float deltaT);
    int   animFirst = 0, animLast = 0;
    bool  animLoop = true;
    float animFps = 8.0f;
    bool  animDone = false;
    bool  animPingPong = false;
    float kfScale[3] = {1.0f / 45.0f, 1.0f / 45.0f, 1.0f / 45.0f};
    std::vector<float> kfPos, kfNrm;    //blended frame, sized once
    std::vector<float> fromPos, fromNrm;    //pose to ease out of (blendFrom)
    float blendTime = 0.0f, blendT = 0.0f;  //blendFrom length and progress in seconds
};