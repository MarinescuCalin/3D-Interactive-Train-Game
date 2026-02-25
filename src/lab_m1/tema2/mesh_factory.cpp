#include "lab_m1/tema2/mesh_factory.h"

#include <vector>
#include <glm/glm.hpp>
#include <glm/gtc/constants.hpp>   // glm::two_pi

using namespace m1;

Mesh* MeshFactory::CreateCone(const std::string& name, float baseSize, float height)
{
    std::vector<VertexFormat> vertices;
    std::vector<unsigned int> indices;

    float h = height;
    float s = baseSize * 0.5f;

    // 4 vertices for square base (Y = 0)
    vertices.emplace_back(glm::vec3(-s, 0, -s), glm::vec3(1, 1, 1)); // 0
    vertices.emplace_back(glm::vec3(s, 0, -s), glm::vec3(1, 1, 1)); // 1
    vertices.emplace_back(glm::vec3(s, 0, s), glm::vec3(1, 1, 1)); // 2
    vertices.emplace_back(glm::vec3(-s, 0, s), glm::vec3(1, 1, 1)); // 3

    // apex (tip)
    vertices.emplace_back(glm::vec3(0, h, 0), glm::vec3(1, 1, 1));   // 4

    // Base (two triangles)
    indices.push_back(0); indices.push_back(1); indices.push_back(2);
    indices.push_back(0); indices.push_back(2); indices.push_back(3);

    // 4 triangular sides
    indices.push_back(0); indices.push_back(1); indices.push_back(4);
    indices.push_back(1); indices.push_back(2); indices.push_back(4);
    indices.push_back(2); indices.push_back(3); indices.push_back(4);
    indices.push_back(3); indices.push_back(0); indices.push_back(4);

    Mesh* mesh = new Mesh(name);
    mesh->InitFromData(vertices, indices);
    return mesh;
}

Mesh* MeshFactory::CreateCylinder(const std::string& name,
    float radius,
    float height,
    int   sectors)
{
    std::vector<VertexFormat> vertices;
    std::vector<unsigned int> indices;

    float halfH = height * 0.5f;

    // side rings
    for (int i = 0; i < sectors; i++) {
        float angle = glm::two_pi<float>() * i / sectors;
        float x = radius * cos(angle);
        float z = radius * sin(angle);

        // bottom ring
        vertices.emplace_back(glm::vec3(x, -halfH, z), glm::vec3(1, 1, 1));
        // top ring
        vertices.emplace_back(glm::vec3(x, +halfH, z), glm::vec3(1, 1, 1));
    }

    // centers
    unsigned int bottomCenterIndex = (unsigned int)vertices.size();
    vertices.emplace_back(glm::vec3(0, -halfH, 0), glm::vec3(1, 1, 1));

    unsigned int topCenterIndex = (unsigned int)vertices.size();
    vertices.emplace_back(glm::vec3(0, +halfH, 0), glm::vec3(1, 1, 1));

    // side quads (two triangles each)
    for (int i = 0; i < sectors; i++) {
        int next = (i + 1) % sectors;

        unsigned int i0 = i * 2;         // bottom i
        unsigned int i1 = i * 2 + 1;     // top i
        unsigned int i2 = next * 2;      // bottom next
        unsigned int i3 = next * 2 + 1;  // top next

        indices.push_back(i0);
        indices.push_back(i1);
        indices.push_back(i2);

        indices.push_back(i2);
        indices.push_back(i1);
        indices.push_back(i3);
    }

    // bottom cap
    for (int i = 0; i < sectors; i++) {
        int next = (i + 1) % sectors;
        indices.push_back(bottomCenterIndex);
        indices.push_back(next * 2);
        indices.push_back(i * 2);
    }

    // top cap
    for (int i = 0; i < sectors; i++) {
        int next = (i + 1) % sectors;
        indices.push_back(topCenterIndex);
        indices.push_back(i * 2 + 1);
        indices.push_back(next * 2 + 1);
    }

    Mesh* mesh = new Mesh(name);
    mesh->InitFromData(vertices, indices);
    return mesh;
}
