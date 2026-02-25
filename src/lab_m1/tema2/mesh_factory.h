#pragma once

#include <string>
#include "core/gpu/mesh.h"   // Mesh, VertexFormat

namespace m1
{
    /// Simple factory for procedural meshes used in Tema2 (and other labs).
    class MeshFactory
    {
    public:
        // Square-base cone, apex on +Y.
        static Mesh* CreateCone(const std::string& name,
            float baseSize,
            float height);

        // Vertical cylinder centered at origin, height along Y.
        static Mesh* CreateCylinder(const std::string& name,
            float radius,
            float height,
            int   sectors = 32);
    };
}
