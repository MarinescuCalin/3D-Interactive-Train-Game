#pragma once
#include <vector>
#include <glm/glm.hpp>

namespace m1
{
    class Tema2;

    enum class RailType
    {
        Surface,
        Bridge,
        Tunnel
    };

    struct RailSegment
    {
        glm::vec3 start;
        glm::vec3 end;
        RailType type;

        float length = 0.0f;

        int startNode = -1;
        int endNode = -1;

        std::vector<int> nextSegments;
    };

    /*
    void RebuildRailCachedData(Tema2* ctx);
    void BuildNodesFromRails(Tema2* ctx);
    int  FindClosestNode(Tema2* ctx, const glm::vec3& p);
    RailType RailTypeFromTerrain(Tema2* ctx, int terrainType);
    glm::vec3 GetGroundClickPoint(Tema2* ctx, int mouseX, int mouseY);
    bool ComputeShortestPath(Tema2* ctx,
        int startNode,
        int goalNode,
        std::vector<int>& outSegments);
        */
}
