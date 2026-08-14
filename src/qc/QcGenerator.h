#pragma once

#include <string>
#include <map>

namespace Model2Source {

struct QcOptions {
    std::string modelName = "custom/model.mdl";
    std::string referenceSmd = "reference.smd";
    std::string physicsSmd = "physics.smd";
    std::string materialPath = "models/custom/model/";
    std::string surfaceProp = "metal";
    float scale = 1.0f;
    bool staticProp = true;
    bool automaticCollision = true;
};

class QcGenerator {
public:
    std::string GenerateQc(const QcOptions& options);
    void SaveQc(const QcOptions& options, const std::string& outputQcPath);
};

} // namespace Model2Source