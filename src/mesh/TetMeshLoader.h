#pragma once
#include "TetMesh.h"
#include <string>

namespace tet_mesh_loader
{
	TetMeshData loadFromMSHFile(const std::string& path);
}
