#include "SmdWriter.h"
#include <filesystem>
#include <iostream>

namespace Model2Source {

void SmdWriter::WriteSmd(const ModelScene& scene, const std::string& outputPath, bool isPhysMesh) {
    // Create directory if it doesn't exist
    std::filesystem::path dirPath = std::filesystem::path(outputPath).parent_path();
    if (!dirPath.empty() && !std::filesystem::exists(dirPath)) {
        std::filesystem::create_directories(dirPath);
    }

    std::stringstream sb;
    sb << "version 1\n";

    // Write Nodes (Bones)
    sb << "nodes\n";
    if (scene.bones.empty()) {
        sb << "  0 \"static_prop_bone\" -1\n";
    } else {
        for (const auto& bone : scene.bones) {
            sb << "  " << bone.id << " \"" << bone.name << "\" " << bone.parentId << "\n";
        }
    }
    sb << "end\n";

    // Write Skeleton
    sb << "skeleton\n";
    sb << "  time 0\n";
    if (scene.bones.empty()) {
        sb << "    0 0.000000 0.000000 0.000000 0.000000 0.000000 0.000000\n";
    } else {
        for (const auto& bone : scene.bones) {
            sb << std::fixed << std::setprecision(6);
            sb << "    " << bone.id
               << " " << bone.position.x
               << " " << bone.position.y
               << " " << bone.position.z
               << " " << bone.rotation.x
               << " " << bone.rotation.y
               << " " << bone.rotation.z << "\n";
        }
    }
    sb << "end\n";

    // Write Triangles
    sb << "triangles\n";
    for (const auto& mesh : scene.meshes) {
        for (const auto& tri : mesh.triangles) {
            std::string matName = isPhysMesh ? "phy" : tri.materialName;
            sb << matName << "\n";

            WriteVertexLine(sb, tri.v1);
            WriteVertexLine(sb, tri.v2);
            WriteVertexLine(sb, tri.v3);
        }
    }
    sb << "end\n";

    // Write to file
    std::ofstream outFile(outputPath);
    if (outFile.is_open()) {
        outFile << sb.str();
        outFile.close();
    } else {
        std::cerr << "Error: Could not open file for writing: " << outputPath << std::endl;
    }
}

void SmdWriter::WriteVertexLine(std::stringstream& sb, const Vertex& v) {
    int parentBone = v.boneWeights.empty() ? 0 : v.boneWeights[0].boneId;

    sb << std::fixed << std::setprecision(6);
    sb << "  " << parentBone
       << " " << v.position.x
       << " " << v.position.y
       << " " << v.position.z
       << " " << v.normal.x
       << " " << v.normal.y
       << " " << v.normal.z
       << " " << v.uv.x
       << " " << v.uv.y;

    if (!v.boneWeights.empty()) {
        sb << " " << v.boneWeights.size();
        for (const auto& bw : v.boneWeights) {
            sb << " " << bw.boneId << " " << std::fixed << std::setprecision(6) << bw.weight;
        }
    }

    sb << "\n";
}

} // namespace Model2Source