#pragma once
#include <vector>

#include "SkinnedVertex.h"
#include "Vertex.h"

struct MeshMaterialInfo
{
	std::string name;
	std::wstring albedoPath;
};

struct MeshData
{
	std::vector<Vertex> vertices;
	std::vector<unsigned int> indices;
	MeshMaterialInfo material;
};

struct SkinnedMeshData
{
	std::vector<SkinnedVertex> vertices;
	std::vector<unsigned int> indices;
	MeshMaterialInfo material;
};