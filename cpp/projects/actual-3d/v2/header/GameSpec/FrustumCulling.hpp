#include "GameCore/Macros.hpp"
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <array>

struct Plane {
    vec3 normal;
    float distance;
};

struct Frustum {
    Plane left, right, top, bottom, near, far;
};

bool isBoxInFrustum(const Frustum& frustum, const vec3 min, const vec3 max) {
    // Check each plane of the frustum
    for (const auto& plane : { frustum.top, frustum.bottom, frustum.right, frustum.left, frustum.far, frustum.near}) {
        // Check if the bounding box is outside the plane
        if (glm::dot(plane.normal, min) + plane.distance > 0) continue;
        if (glm::dot(plane.normal, max) + plane.distance > 0) continue;
        return false; // Box is outside the frustum
    }
    return true; // Box is inside the frustum
}

Frustum extractFrustum(const mat4 vpMatrix) {
    Frustum frustum;

    // Left plane
    frustum.left.normal.x = vpMatrix[0][3] + vpMatrix[0][0];
    frustum.left.normal.y = vpMatrix[1][3] + vpMatrix[1][0];
    frustum.left.normal.z = vpMatrix[2][3] + vpMatrix[2][0];
    frustum.left.distance = vpMatrix[3][3] + vpMatrix[3][0];

    // Right plane
    frustum.right.normal.x = vpMatrix[0][3] - vpMatrix[0][0];
    frustum.right.normal.y = vpMatrix[1][3] - vpMatrix[1][0];
    frustum.right.normal.z = vpMatrix[2][3] - vpMatrix[2][0];
    frustum.right.distance = vpMatrix[3][3] - vpMatrix[3][0];

    // Top plane
    frustum.top.normal.x = vpMatrix[0][3] - vpMatrix[0][1];
    frustum.top.normal.y = vpMatrix[1][3] - vpMatrix[1][1];
    frustum.top.normal.z = vpMatrix[2][3] - vpMatrix[2][1];
    frustum.top.distance = vpMatrix[3][3] - vpMatrix[3][1];

    // Bottom plane
    frustum.bottom.normal.x = vpMatrix[0][3] + vpMatrix[0][1];
    frustum.bottom.normal.y = vpMatrix[1][3] + vpMatrix[1][1];
    frustum.bottom.normal.z = vpMatrix[2][3] + vpMatrix[2][1];
    frustum.bottom.distance = vpMatrix[3][3] + vpMatrix[3][1];

    // Near plane
    frustum.near.normal.x = vpMatrix[0][3] + vpMatrix[0][2];
    frustum.near.normal.y = vpMatrix[1][3] + vpMatrix[1][2];
    frustum.near.normal.z = vpMatrix[2][3] + vpMatrix[2][2];
    frustum.near.distance = vpMatrix[3][3] + vpMatrix[3][2];

    // Far plane
    frustum.far.normal.x = vpMatrix[0][3] - vpMatrix[0][2];
    frustum.far.normal.y = vpMatrix[1][3] - vpMatrix[1][2];
    frustum.far.normal.z = vpMatrix[2][3] - vpMatrix[2][2];
    frustum.far.distance = vpMatrix[3][3] - vpMatrix[3][2];

    // Normalize the planes
    if(1)
    for (auto& plane : { &frustum.left, &frustum.right, &frustum.top, &frustum.bottom, &frustum.near, &frustum.far }) {
        float length = glm::length(plane->normal);
        plane->normal /= length;
        plane->distance /= length;
    }

    return frustum;
}

//int main() {
//    // Example: Define the view-projection matrix (normally you get this from your rendering pipeline)
//    glm::mat4 view = glm::lookAt(glm::vec3(0, 0, 5), glm::vec3(0, 0, 0), glm::vec3(0, 1, 0));
//    glm::mat4 projection = glm::perspective(glm::radians(45.0f), 4.0f / 3.0f, 0.1f, 100.0f);
//    glm::mat4 vpMatrix = projection * view;
//
//    // Extract the frustum
//    Frustum frustum = extractFrustum(vpMatrix);
//
//    // Output the frustum planes (for debugging purposes)
//    for (const auto& plane : { frustum.left, frustum.right, frustum.top, frustum.bottom, frustum.near, frustum.far }) {
//        std::cout << "Plane normal: (" << plane.normal.x << ", " << plane.normal.y << ", " << plane.normal.z << "), Distance: " << plane.distance << std::endl;
//    }
//
//    return 0;
//}
