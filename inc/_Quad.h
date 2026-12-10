#pragma once

#include<_TexLdr.h>
#include<_Common.h>
class _Quad
{
public:
    _Quad();
    virtual ~_Quad();

    vec3 rot;
    vec3 pos;
    vec3 scale;

    void initQuad(const char*);
    void drawQuad();
    void updateQuad();

    GLuint vboPos, vboTex;
    _TexLdr* myTex = new _TexLdr();

    float xMin = 0;
    float xMax = 1;
    float yMin = 0;
    float yMax = 1;

    float verticies[12] = { 1.0,1.0,0,  //top right
                         1.0,-1.0,0, //bottom right
                         -1.0,-1.0,0,//bottom left
                         -1.0,1.0,0  // top left
    };

    float texCoord[8] = { xMax,yMin,
                         xMax,yMax,
                         xMin,yMax,
                         xMin,yMin
    };
};

