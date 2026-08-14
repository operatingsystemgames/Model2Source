#pragma once

#include "../include/ModelData.h"
#include <string>
#include <assimp/mesh.h>

namespace Model2Source {

struct ModelImporterOptions {
    bool scaleUnits = true;
    float scaleFactor = 1.0f;
    bool swapUpAxis = true; // Y-up to Z-up for Source Engine
    bool generateRootBoneIfMissing = true;
};

class ModelImporter {
public:
    ModelScene Import(const std::string& filePath, const ModelImporterOptions& options = ModelImporterOptions());

private:
    Vertex ExtractVertex(const aiMesh* mesh, unsigned int index, const ModelImporterOptions& options);
};

} // namespace Model2Source