#include "ModelImporter.h"
#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>
#include <filesystem>
#include <iostream>
#include <algorithm>

namespace Model2Source {

ModelScene ModelImporter::Import(const std::string& filePath, const ModelImporterOptions& options) {
    if (!std::filesystem::exists(filePath)) {
        throw std::runtime_error("Model file not found: " + filePath);
    }

    Assimp::Importer importer;
    unsigned int postProcessFlags = aiProcess_Triangulate |
                                   aiProcess_GenNormals |
                                   aiProcess_CalcTangentSpace |
                                   aiProcess_FlipUVs |
                                   aiProcess_LimitBoneWeights;

    const aiScene* scene = importer.ReadFile(filePath, postProcessFlags);
    if (!scene || scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE || !scene->mRootNode) {
        throw std::runtime_error("Failed to import 3D model file: " + filePath);
    }

    ModelScene modelScene;
    modelScene.name = std::filesystem::path(filePath).stem().string();

    // Setup default root bone
    BoneNode rootBone;
    rootBone.id = 0;
    rootBone.name = "static_prop_bone";
    rootBone.parentId = -1;
    rootBone.position = glm::vec3(0, 0, 0);
    rootBone.rotation = glm::vec3(0, 0, 0);
    modelScene.bones.push_back(rootBone);

    std::vector<std::string> materialNames;
    if (scene->HasMaterials()) {
        for (unsigned int i = 0; i < scene->mNumMaterials; i++) {
            aiMaterial* mat = scene->mMaterials[i];
            aiString matName;
            aiGetMaterialString(mat, AI_MATKEY_NAME, &matName);

            std::string name = matName.length > 0 ? matName.C_Str() : "material_default";
            // Sanitize material name
            std::replace(name.begin(), name.end(), ' ', '_');
            std::replace(name.begin(), name.end(), '#', '_');
            std::replace(name.begin(), name.end(), '.', '_');
            materialNames.push_back(name);

            if (mat->GetTextureCount(aiTextureType_DIFFUSE) > 0) {
                aiString texPath;
                if (aiGetMaterialTexture(mat, aiTextureType_DIFFUSE, 0, &texPath) == AI_SUCCESS) {
                    std::string fullTexPath = texPath.C_Str();
                    if (!fullTexPath.empty()) {
                        if (fullTexPath.find(':') != std::string::npos) {
                            // Absolute path
                            if (std::filesystem::exists(fullTexPath)) {
                                modelScene.materialTexturePaths.push_back(fullTexPath);
                            }
                        } else {
                            // Relative path
                            std::string combinedPath = (std::filesystem::path(filePath).parent_path() / fullTexPath).string();
                            if (std::filesystem::exists(combinedPath)) {
                                modelScene.materialTexturePaths.push_back(combinedPath);
                            }
                        }
                    }
                }
            }
        }
    }

    // Extract Meshes
    if (scene->HasMeshes()) {
        for (unsigned int i = 0; i < scene->mNumMeshes; i++) {
            aiMesh* mesh = scene->mMeshes[i];
            MeshData meshData;
            meshData.name = mesh->mName.length > 0 ? mesh->mName.C_Str() : "submesh";

            std::string matName = "material_default";
            if (mesh->mMaterialIndex >= 0 && mesh->mMaterialIndex < materialNames.size()) {
                matName = materialNames[mesh->mMaterialIndex];
            }

            for (unsigned int j = 0; j < mesh->mNumFaces; j++) {
                aiFace face = mesh->mFaces[j];
                if (face.mNumIndices != 3) continue;

                Triangle tri;
                tri.materialName = matName;
                tri.v1 = ExtractVertex(mesh, face.mIndices[0], options);
                tri.v2 = ExtractVertex(mesh, face.mIndices[1], options);
                tri.v3 = ExtractVertex(mesh, face.mIndices[2], options);

                meshData.triangles.push_back(tri);
            }

            modelScene.meshes.push_back(meshData);
        }
    }

    return modelScene;
}

Vertex ModelImporter::ExtractVertex(const aiMesh* mesh, unsigned int index, const ModelImporterOptions& options) {
    aiVector3D pos = mesh->mVertices[index];
    aiVector3D norm = mesh->HasNormals() ? mesh->mNormals[index] : aiVector3D(0.0f, 1.0f, 0.0f);
    aiVector3D uv = mesh->HasTextureCoords(0) ? mesh->mTextureCoords[0][index] : aiVector3D(0.0f, 0.0f, 0.0f);

    glm::vec3 vPos(pos.x, pos.y, pos.z);
    glm::vec3 vNorm(norm.x, norm.y, norm.z);
    glm::vec2 vUv(uv.x, uv.y);

    // Apply Coordinate swap for Source Engine (Y-up -> Z-up if enabled)
    if (options.swapUpAxis) {
        vPos = glm::vec3(vPos.x, vPos.z, vPos.y);
        vNorm = glm::vec3(vNorm.x, vNorm.z, vNorm.y);
    }

    // Apply Scaling
    if (options.scaleFactor != 1.0f) {
        vPos.x *= options.scaleFactor;
        vPos.y *= options.scaleFactor;
        vPos.z *= options.scaleFactor;
    }

    Vertex vertex;
    vertex.position = vPos;
    vertex.normal = vNorm;
    vertex.uv = vUv;

    // Default bone weight pointing to root bone (0)
    BoneWeight weight;
    weight.boneId = 0;
    weight.weight = 1.0f;
    vertex.boneWeights.push_back(weight);

    return vertex;
}

} // namespace Model2Source