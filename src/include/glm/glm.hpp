#pragma once

// Simple placeholder for GLM to allow compilation
// In a real implementation, you would use the actual GLM library

namespace glm {
    struct vec2 {
        float x, y;
        vec2(float x = 0, float y = 0) : x(x), y(y) {}
    };

    struct vec3 {
        float x, y, z;
        vec3(float x = 0, float y = 0, float z = 0) : x(x), y(y), z(z) {}
    };

    struct vec4 {
        float x, y, z, w;
        vec4(float x = 0, float y = 0, float z = 0, float w = 0) : x(x), y(y), z(z), w(w) {}
    };
}