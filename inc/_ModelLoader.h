#pragma once
#include<_Common.h>

#include <assimp/cimport.h>
#include <assimp/scene.h>
#include <assimp/postprocess.h>

#include<_TexLdr.h>

class _ModelLoader
{

public:
	const aiScene* scene = nullptr;
	float angle = 0.0f;
	float timer = 0;
	float unitScale = 1.0f;	//scales the model to a radius of 1
	aiVector3D bbMin, bbMax;	//bounding box with the node transforms applied (what recursive_render draws)

	_TexLdr* myTex = new _TexLdr();

	_ModelLoader();
	~_ModelLoader();
	void modelInit(const char*, const char*);
	void recursive_render(const aiScene* sc, const aiNode* nd);
	void calcBounds(const aiNode* nd, const aiMatrix4x4& parent);
	void display(float);

	

};

