#include "_Anim3D.h"
#include <iostream>

using namespace std;

_Anim3D::_Anim3D()
{
    currentAnimTime = 0.0f;
    currentAnimIndex = 0;
    timer = 0;
    angle = 0;
    myTex = new _TexLdr();
    scene = nullptr;
    ownsScene = false;
}

_Anim3D::~_Anim3D()
{
    // Only the _Anim3D that loaded the model frees it; shared copies just borrow it
    if (ownsScene) {
        // Clean up GPU memory
        for (auto& vbo : meshVBOs) {
            glDeleteBuffers(1, &vbo.vboVertices);
            if (vbo.hasNormals) glDeleteBuffers(1, &vbo.vboNormals);
            if (vbo.hasTexCoords) glDeleteBuffers(1, &vbo.vboTexCoords);
            glDeleteBuffers(1, &vbo.eboIndices);
        }

        if (scene) {
            aiReleaseImport(scene);
        }
    }
    delete myTex;
}

static bool isKeyframeFile(const char* fileName) {
    std::string f(fileName);
    size_t dot = f.find_last_of('.');
    if (dot == std::string::npos) return false;
    std::string ext = f.substr(dot);
    for (char& c : ext) c = (char)std::tolower((unsigned char)c);
    return ext == ".md2" || ext == ".md3";
}

void _Anim3D::modelInit(const char* fileName, GLuint ID) {
    texID = ID;

    // .md2/.md3: Assimp would only load frame 0, so use the keyframe loader (all frames kept)
    if (isKeyframeFile(fileName)) {
        md2 = Md2Model::loadShared(fileName);  //parsed once, shared by every instance using this file
        if (!md2) {
            std::cerr << "Error loading model: " << fileName << std::endl;
            return;
        }
        animFirst = animLast = -1;  //force setRange to apply
        setRange(0, md2->numFrames() - 1, true, 8.0f);
        return;
    }
    md2.reset();

    scene = aiImportFile(fileName,
        aiProcess_Triangulate |
        aiProcess_GenSmoothNormals |
        aiProcess_FlipUVs |
        aiProcess_LimitBoneWeights);

    texID = ID;
    ownsScene = true;

    if (!scene) {
        std::cerr << "Error loading model: " << aiGetErrorString() << std::endl;
        return;
    }

    // --- Generate VBOs for each Mesh ---
    meshVBOs.resize(scene->mNumMeshes);
    for (unsigned int m = 0; m < scene->mNumMeshes; ++m) {
        aiMesh* mesh = scene->mMeshes[m];
        MeshVBO& vbo = meshVBOs[m];

        // Vertices (GL_DYNAMIC_DRAW because CPU skinning updates them every frame)
        glGenBuffers(1, &vbo.vboVertices);
        glBindBuffer(GL_ARRAY_BUFFER, vbo.vboVertices);
        glBufferData(GL_ARRAY_BUFFER, mesh->mNumVertices * sizeof(aiVector3D), mesh->mVertices, GL_DYNAMIC_DRAW);

        // Normals (GL_DYNAMIC_DRAW)
        vbo.hasNormals = mesh->HasNormals();
        if (vbo.hasNormals) {
            glGenBuffers(1, &vbo.vboNormals);
            glBindBuffer(GL_ARRAY_BUFFER, vbo.vboNormals);
            glBufferData(GL_ARRAY_BUFFER, mesh->mNumVertices * sizeof(aiVector3D), mesh->mNormals, GL_DYNAMIC_DRAW);
        }

        // Texture Coordinates (GL_STATIC_DRAW since UVs rarely change)
        vbo.hasTexCoords = mesh->HasTextureCoords(0);
        if (vbo.hasTexCoords) {
            std::vector<float> texCoords;
            texCoords.reserve(mesh->mNumVertices * 2);
            for (unsigned int i = 0; i < mesh->mNumVertices; ++i) {
                texCoords.push_back(mesh->mTextureCoords[0][i].x);
                texCoords.push_back(mesh->mTextureCoords[0][i].y);
            }
            glGenBuffers(1, &vbo.vboTexCoords);
            glBindBuffer(GL_ARRAY_BUFFER, vbo.vboTexCoords);
            glBufferData(GL_ARRAY_BUFFER, texCoords.size() * sizeof(float), texCoords.data(), GL_STATIC_DRAW);
        }

        // Indices (GL_STATIC_DRAW)
        std::vector<unsigned int> indices;
        for (unsigned int t = 0; t < mesh->mNumFaces; ++t) {
            aiFace* face = &mesh->mFaces[t];
            for (unsigned int i = 0; i < face->mNumIndices; i++) {
                indices.push_back(face->mIndices[i]);
            }
        }
        vbo.numIndices = indices.size();
        glGenBuffers(1, &vbo.eboIndices);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, vbo.eboIndices);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);
    }

    // Unbind buffers
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);

    // --- Calculate Bounding Box for Automatic Scaling & Centering ---
    aiVector3D minB(1e10f, 1e10f, 1e10f);
    aiVector3D maxB(-1e10f, -1e10f, -1e10f);
    for (unsigned int m = 0; m < scene->mNumMeshes; ++m) {
        aiMesh* mesh = scene->mMeshes[m];
        for (unsigned int v = 0; v < mesh->mNumVertices; ++v) {
            aiVector3D pt = mesh->mVertices[v];
            if (pt.x < minB.x) minB.x = pt.x;
            if (pt.y < minB.y) minB.y = pt.y;
            if (pt.z < minB.z) minB.z = pt.z;
            if (pt.x > maxB.x) maxB.x = pt.x;
            if (pt.y > maxB.y) maxB.y = pt.y;
            if (pt.z > maxB.z) maxB.z = pt.z;
        }
    }
    aiVector3D size = maxB - minB;
    float maxDim = max(size.x, max(size.y, size.z));
    modelScale = (maxDim > 0.0001f) ? (2.0f / maxDim) : 1.0f;
    modelCenter = (minB + maxB) * 0.5f;
}

void _Anim3D::modelInit(const _Anim3D& source) {
    if (source.md2) {   //keyframe model: share the frame data, keep our own playback state
        md2 = source.md2;
        texID = source.texID;
        for (int k = 0; k < 3; k++) kfScale[k] = source.kfScale[k];
        animFirst = source.animFirst;
        animLast = source.animLast;
        animLoop = source.animLoop;
        animFps = source.animFps;
        resetAnim();
        return;
    }
    md2.reset();
    // Point at the already-loaded scene, buffers and texture instead of loading them again
    scene = source.scene;
    texID = source.texID;
    meshVBOs = source.meshVBOs;
    modelScale = source.modelScale;
    modelCenter = source.modelCenter;
    ownsScene = false;
}

void _Anim3D::evaluateBones(const aiAnimation* anim, const aiNode* nd, const aiMatrix4x4& parentTransform) {
    std::string nodeName(nd->mName.C_Str());
    aiMatrix4x4 localTransform = nd->mTransformation;

    if (anim) {
        const aiNodeAnim* channel = nullptr;
        for (unsigned int i = 0; i < anim->mNumChannels; ++i) {
            if (nodeName == anim->mChannels[i]->mNodeName.C_Str()) {
                channel = anim->mChannels[i];
                break;
            }
        }

        if (channel) {
            float ticksPerSec = (anim->mTicksPerSecond != 0.0) ? (float)anim->mTicksPerSecond : 25.0f;
            float duration = (anim->mDuration > 0.0) ? (float)anim->mDuration : 1.0f;
            float skeletalTime = std::fmod(currentAnimTime * ticksPerSec, duration);

            unsigned int posIdx = 0, rotIdx = 0, sclIdx = 0;
            for (unsigned int i = 0; i < channel->mNumPositionKeys - 1; ++i)
                if (skeletalTime >= channel->mPositionKeys[i + 1].mTime) posIdx = i + 1;
            for (unsigned int i = 0; i < channel->mNumRotationKeys - 1; ++i)
                if (skeletalTime >= channel->mRotationKeys[i + 1].mTime) rotIdx = i + 1;
            for (unsigned int i = 0; i < channel->mNumScalingKeys - 1; ++i)
                if (skeletalTime >= channel->mScalingKeys[i + 1].mTime) sclIdx = i + 1;

            aiMatrix4x4 matRot = aiMatrix4x4(channel->mRotationKeys[rotIdx].mValue.GetMatrix());
            aiMatrix4x4 matScl, matPos;
            aiMatrix4x4::Scaling(channel->mScalingKeys[sclIdx].mValue, matScl);
            aiMatrix4x4::Translation(channel->mPositionKeys[posIdx].mValue, matPos);

            localTransform = matPos * matRot * matScl;
        }
    }

    aiMatrix4x4 globalTransform = parentTransform * localTransform;
    boneTransforms[nodeName] = globalTransform;

    for (unsigned int i = 0; i < nd->mNumChildren; ++i) {
        evaluateBones(anim, nd->mChildren[i], globalTransform);
    }
}

void _Anim3D::recursive_render(const aiScene* sc, const aiNode* nd, int specificFrame) {
    aiMatrix4x4 m = nd->mTransformation;

    if (sc->HasAnimations() && sc->mMeshes && sc->mMeshes[0]->mNumBones > 0) {
        m = aiMatrix4x4();
    }
    else if (sc->HasAnimations()) {
        m = boneTransforms[nd->mName.C_Str()];
    }

    aiTransposeMatrix4(&m);
    glMultMatrixf((float*)&m);

    aiMatrix4x4 globalInverse = sc->mRootNode->mTransformation;
    globalInverse.Inverse();

    for (unsigned int n = 0; n < nd->mNumMeshes; ++n) {
        unsigned int meshIndex = nd->mMeshes[n];
        const aiMesh* mesh = sc->mMeshes[meshIndex];
        MeshVBO& vbo = meshVBOs[meshIndex];

        bool isSkeletal = mesh->mNumBones > 0;
        bool isMorphAnim = mesh->mNumAnimMeshes > 0;

        std::vector<aiVector3D> finalVertices(mesh->mNumVertices, aiVector3D(0.0f, 0.0f, 0.0f));
        std::vector<aiVector3D> finalNormals(mesh->mNumVertices, aiVector3D(0.0f, 0.0f, 0.0f));

        // 1. CPU Skeletal Skinning
        if (isSkeletal) {
            for (unsigned int b = 0; b < mesh->mNumBones; ++b) {
                aiBone* bone = mesh->mBones[b];
                std::string boneName(bone->mName.C_Str());

                aiMatrix4x4 finalBoneMat = globalInverse * boneTransforms[boneName] * bone->mOffsetMatrix;
                aiMatrix3x3 normalMat = aiMatrix3x3(finalBoneMat);

                for (unsigned int w = 0; w < bone->mNumWeights; ++w) {
                    int vId = bone->mWeights[w].mVertexId;
                    float weight = bone->mWeights[w].mWeight;

                    finalVertices[vId] += (finalBoneMat * mesh->mVertices[vId]) * weight;
                    if (mesh->mNormals) {
                        finalNormals[vId] += (normalMat * mesh->mNormals[vId]) * weight;
                    }
                }
            }
        }
        // 2. CPU Morph Targets
        else if (isMorphAnim) {
            int numFrames = mesh->mNumAnimMeshes;
            float fps = 10.0f;
            float frameTime = currentAnimTime * fps;

            int frame1 = static_cast<int>(frameTime) % numFrames;
            int frame2 = (frame1 + 1) % numFrames;
            float blendFactor = frameTime - std::floor(frameTime);

            aiAnimMesh* am1 = mesh->mAnimMeshes[frame1];
            aiAnimMesh* am2 = mesh->mAnimMeshes[frame2];

            for (unsigned int i = 0; i < mesh->mNumVertices; ++i) {
                if (am1->mVertices && am2->mVertices) {
                    finalVertices[i] = am1->mVertices[i] + (am2->mVertices[i] - am1->mVertices[i]) * blendFactor;
                }
                if (am1->mNormals && am2->mNormals) {
                    finalNormals[i] = am1->mNormals[i] + (am2->mNormals[i] - am1->mNormals[i]) * blendFactor;
                }
            }
        }
        // 3. Static Mesh Fallback (Fill buffers natively so they can still be drawn via VBO)
        else {
            for (unsigned int i = 0; i < mesh->mNumVertices; ++i) {
                finalVertices[i] = mesh->mVertices[i];
                if (mesh->mNormals) finalNormals[i] = mesh->mNormals[i];
            }
        }

        // --- Upload Dynamically Updated Data to VBOs ---
        glBindBuffer(GL_ARRAY_BUFFER, vbo.vboVertices);
        glBufferSubData(GL_ARRAY_BUFFER, 0, finalVertices.size() * sizeof(aiVector3D), finalVertices.data());

        if (vbo.hasNormals) {
            glBindBuffer(GL_ARRAY_BUFFER, vbo.vboNormals);
            glBufferSubData(GL_ARRAY_BUFFER, 0, finalNormals.size() * sizeof(aiVector3D), finalNormals.data());
        }

        // --- Render via Client States and Element Arrays ---
        glEnableClientState(GL_VERTEX_ARRAY);
        glBindBuffer(GL_ARRAY_BUFFER, vbo.vboVertices);
        glVertexPointer(3, GL_FLOAT, 0, (void*)0);

        if (vbo.hasNormals) {
            glEnableClientState(GL_NORMAL_ARRAY);
            glBindBuffer(GL_ARRAY_BUFFER, vbo.vboNormals);
            glNormalPointer(GL_FLOAT, 0, (void*)0);
        }

        if (vbo.hasTexCoords) {
            glEnableClientState(GL_TEXTURE_COORD_ARRAY);
            glBindBuffer(GL_ARRAY_BUFFER, vbo.vboTexCoords);
            glTexCoordPointer(2, GL_FLOAT, 0, (void*)0);
        }

        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, vbo.eboIndices);
        glDrawElements(GL_TRIANGLES, vbo.numIndices, GL_UNSIGNED_INT, (void*)0);

        // --- Cleanup State ---
        glDisableClientState(GL_VERTEX_ARRAY);
        if (vbo.hasNormals) glDisableClientState(GL_NORMAL_ARRAY);
        if (vbo.hasTexCoords) glDisableClientState(GL_TEXTURE_COORD_ARRAY);

        glBindBuffer(GL_ARRAY_BUFFER, 0);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
    }

    for (unsigned int i = 0; i < nd->mNumChildren; ++i) {
        recursive_render(sc, nd->mChildren[i], specificFrame);
    }
}

void _Anim3D::display(float deltaT) {
    if (md2) {
        displayKeyframe(deltaT);
        return;
    }
    if (scene) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texID);

        glPushMatrix();

        glScalef(modelScale, modelScale, modelScale);

        currentAnimTime += deltaT;

        aiAnimation* anim = scene->HasAnimations() ? scene->mAnimations[currentAnimIndex] : nullptr;
        evaluateBones(anim, scene->mRootNode, aiMatrix4x4());

        recursive_render(scene, scene->mRootNode, -1);

        glPopMatrix();
    }
}

// ---------------- Keyframe (.md2 / .md3) playback ----------------

void _Anim3D::setRange(int first, int last, bool loop, float fps, bool pingPong) {
    if (!md2) return;
    int n = md2->numFrames();
    if (first > last) std::swap(first, last);
    first = (first < 0) ? 0 : (first > n - 1 ? n - 1 : first);
    last = (last < 0) ? 0 : (last > n - 1 ? n - 1 : last);

    bool changed = (first != animFirst || last != animLast || loop != animLoop || pingPong != animPingPong);
    animFirst = first;
    animLast = last;
    animLoop = loop;
    animPingPong = pingPong;
    animFps = (fps > 0.0f) ? fps : 8.0f;
    if (changed) resetAnim();   //calling this every frame with the same range is harmless
}

bool _Anim3D::setSequence(const char* namePrefix, bool loop, float fps, bool pingPong) {
    int first, last;
    if (!md2 || !md2->findSequence(namePrefix, first, last)) {
        std::cout << "Animation \"" << namePrefix << "\" not found in " << (md2 ? md2->path : std::string("(no keyframe model)")) << std::endl;
        return false;
    }
    setRange(first, last, loop, fps, pingPong);
    return true;
}

void _Anim3D::blendFrom(const _Anim3D& src, float seconds) {
    if (src.kfPos.empty() || seconds <= 0.0f) return;   //src hasn't drawn yet: nothing to ease out of
    fromPos = src.kfPos;    //copy first: src can be this same instance
    fromNrm = src.kfNrm;
    blendTime = seconds;
    blendT = 0.0f;
}

void _Anim3D::setFrame(int frame) {
    setRange(frame, frame, false, animFps, false);
}

void _Anim3D::resetAnim() {
    currentAnimTime = 0.0f;
    animDone = false;
}

bool _Anim3D::isFinished() const {
    return md2 && !animLoop && animDone;
}

int _Anim3D::frameCount() const {
    return md2 ? md2->numFrames() : 0;
}

void _Anim3D::setScale(float s) {
    kfScale[0] = kfScale[1] = kfScale[2] = s;
}

void _Anim3D::setScale3(float x, float y, float z) {
    kfScale[0] = x;
    kfScale[1] = y;
    kfScale[2] = z;
}

float _Anim3D::modelHeight() const {
    return md2 ? md2->maxB[1] - md2->minB[1] : 0.0f;
}

float _Anim3D::minY() const {
    return md2 ? md2->minB[1] * kfScale[1] : 0.0f;
}

void _Anim3D::setHeight(float worldHeight) {
    float h = modelHeight();
    if (h > 0.0001f) setScale(worldHeight / h);
}

void _Anim3D::displayKeyframe(float deltaT) {
    const Md2Model& m = *md2;
    if (m.numVerts == 0 || m.indices.empty()) return;

    // --- Pick the two frames to blend ---
    currentAnimTime += deltaT;
    int count = animLast - animFirst + 1;
    float t = currentAnimTime * animFps;
    int i, j;
    float blend;
    if (animPingPong) {     //first..last..first once, then hold the first frame
        int len = 2 * (count - 1);  //steps in the round trip
        if (t >= len) {
            i = j = 0;
            blend = 0.0f;
            animDone = true;
        }
        else {
            int k = (int)std::floor(t);
            i = (k <= count - 1) ? k : len - k;
            j = (k + 1 <= count - 1) ? k + 1 : len - (k + 1);
            blend = t - std::floor(t);
        }
    }
    else if (animLoop) {
        i = (int)std::floor(t) % count;
        j = (i + 1) % count;
        blend = t - std::floor(t);
    }
    else if (t >= count - 1) {  //play once, then hold the last frame
        i = j = count - 1;
        blend = 0.0f;
        animDone = true;
    }
    else {
        i = (int)std::floor(t);
        j = i + 1;
        blend = t - std::floor(t);
    }
    const Md2Frame& fa = m.frames[animFirst + i];
    const Md2Frame& fb = m.frames[animFirst + j];

    // --- Blend positions and normals into this instance's scratch buffers ---
    size_t n = (size_t)m.numVerts * 3;
    kfPos.resize(n);
    kfNrm.resize(n);
    for (size_t k = 0; k < n; k++) kfPos[k] = fa.positions[k] + (fb.positions[k] - fa.positions[k]) * blend;
    for (size_t v = 0; v < n; v += 3) {
        float x = fa.normals[v] + (fb.normals[v] - fa.normals[v]) * blend;
        float y = fa.normals[v + 1] + (fb.normals[v + 1] - fa.normals[v + 1]) * blend;
        float z = fa.normals[v + 2] + (fb.normals[v + 2] - fa.normals[v + 2]) * blend;
        float len = std::sqrt(x * x + y * y + z * z);
        if (len < 1e-8f) { x = 0; y = 1; z = 0; len = 1; }
        kfNrm[v] = x / len;
        kfNrm[v + 1] = y / len;
        kfNrm[v + 2] = z / len;
    }

    // --- Ease out of the pose given to blendFrom ---
    if (blendT < blendTime && fromPos.size() == n && fromNrm.size() == n) {
        float w = blendT / blendTime;   //0 = old pose, 1 = this animation
        for (size_t k = 0; k < n; k++) kfPos[k] = fromPos[k] + (kfPos[k] - fromPos[k]) * w;
        for (size_t v = 0; v < n; v += 3) {
            float x = fromNrm[v] + (kfNrm[v] - fromNrm[v]) * w;
            float y = fromNrm[v + 1] + (kfNrm[v + 1] - fromNrm[v + 1]) * w;
            float z = fromNrm[v + 2] + (kfNrm[v + 2] - fromNrm[v + 2]) * w;
            float len = std::sqrt(x * x + y * y + z * z);
            if (len < 1e-8f) { x = 0; y = 1; z = 0; len = 1; }
            kfNrm[v] = x / len;
            kfNrm[v + 1] = y / len;
            kfNrm[v + 2] = z / len;
        }
        blendT += deltaT;
    }

    // --- Draw from client-side arrays (no GL objects to lose when the context is recreated) ---
    glPushAttrib(GL_ENABLE_BIT | GL_TEXTURE_BIT);
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, texID);
    glEnable(GL_NORMALIZE);     //glScalef below would otherwise scale the normals and break lighting

    glPushMatrix();
    glScalef(kfScale[0], kfScale[1], kfScale[2]);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);

    glEnableClientState(GL_VERTEX_ARRAY);
    glEnableClientState(GL_NORMAL_ARRAY);
    glEnableClientState(GL_TEXTURE_COORD_ARRAY);
    glVertexPointer(3, GL_FLOAT, 0, kfPos.data());
    glNormalPointer(GL_FLOAT, 0, kfNrm.data());
    glTexCoordPointer(2, GL_FLOAT, 0, m.texCoords.data());

    glDrawElements(GL_TRIANGLES, (GLsizei)m.indices.size(), GL_UNSIGNED_INT, m.indices.data());

    glDisableClientState(GL_VERTEX_ARRAY);
    glDisableClientState(GL_NORMAL_ARRAY);
    glDisableClientState(GL_TEXTURE_COORD_ARRAY);

    glPopMatrix();
    glPopAttrib();
}
