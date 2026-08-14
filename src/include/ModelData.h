#pragma once

#include <vector>
#include <string>
#include <glm/glm.hpp>

namespace Model2Source {

struct BoneWeight {
    int boneId;
    float weight;
};

struct Vertex {
    glm::vec3 position;
    glm::vec3 normal;
    glm::vec2 uv;
    std::vector<BoneWeight> boneWeights;
};

struct Triangle {
    Vertex v1;
    Vertex v2;
    Vertex v3;
    std::string materialName;
};

struct MeshData {
    std::string name;
    std::vector<Triangle> triangles;
};

struct BoneNode {
    int id;
    std::string name;
    int parentId;
    glm::vec3 position;
    glm::vec3 rotation; // Euler angles in radians
};

struct ModelScene {
    std::string name;
    std::vector<BoneNode> bones;
    std::vector<MeshData> meshes;
    std::vector<std::string> materialTexturePaths;
};

} // namespace Model2Source