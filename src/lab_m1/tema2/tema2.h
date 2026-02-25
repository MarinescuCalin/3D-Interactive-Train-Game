#pragma once

#include "components/simple_scene.h"
#include "components/text_renderer.h"
#include "lab_m1/tema2/rail_system.h"

namespace m1
{
    class Tema2 : public gfxc::SimpleScene
    {
    public:
        // Lifecycle
        Tema2();
        ~Tema2() override;

        void Init() override;

        // Game Types
        enum class TerrainType
        {
            Plain,
            Water,
            Mountain
        };

        struct TerrainTile
        {
            glm::vec3 position;
            float size;
            TerrainType type;
        };

        enum class PassengerState
        {
            Waiting,
            OnTrain,
            Arrived
        };

        struct Passenger
        {
            int    currentStation;   // index in stations
            int    targetStation;    // index in stations
            PassengerState state;

            // local offset in station for drawing (small grid)
            glm::vec3 localOffset;
        };

        enum class StationType
        {
            Cube,
            Sphere,
            Pyramid
        };

        struct Station
        {
            glm::vec3 position;
            StationType type;

            std::vector<int> passengers;   // indices into passengers vector

            float spawnTimer = 0.0f;
            float spawnInterval = 8.0f;    // seconds between passengers (slower)
        };

        struct Train
        {
            int currentSegment = -1;
            float segmentT = 0.0f;
            int currentNode = -1;

            std::vector<int> pathSegments;
            int pathStep = 0;

            float speed = 0.0f;
            glm::vec3 position = glm::vec3(0.0f);
            float headingY = 0.0f;
            int wagonCount = 0;
        };

    private:
        // SimpleScene overrides
        void FrameStart() override;
        void Update(float deltaTimeSeconds) override;
        void FrameEnd() override;

        void OnInputUpdate(float deltaTime, int mods) override;
        void OnKeyPress(int key, int mods) override;
        void OnKeyRelease(int key, int mods) override;
        void OnMouseMove(int mouseX, int mouseY, int deltaX, int deltaY) override;
        void OnMouseBtnPress(int mouseX, int mouseY, int button, int mods) override;
        void OnMouseBtnRelease(int mouseX, int mouseY, int button, int mods) override;
        void OnMouseScroll(int mouseX, int mouseY, int offsetX, int offsetY) override;
        void OnWindowResize(int width, int height) override;

        // Rendering helpers
        void RenderMesh(Mesh* mesh, Shader* shader,
            const glm::mat4& modelMatrix,
            const glm::vec3& color);

        void RenderMesh(Mesh* mesh, Shader* shader,
            const glm::mat4& modelMatrix,
            const glm::vec3& color,
            float occupancy);

    protected:
        // High-level scene rendering
        void RenderScene();
        void RenderTerrain();
        void RenderRails();
        void RenderStations();
        void RenderPassengers();
        void RenderTrain(const Train& train);
        void RenderRailNodes();

        void RenderMiniMap();
        void RenderTrainMinimap();
        void RenderGameOverScreen();

        // Game logic helpers
        void UpdateSpawns(float dt);
        void HandleStationsAndPassengers(float dt);
        void UpdateTrainAI(float dt);
        void UpdateTrainMovement(float dt);

        void AddWagon();
        void RecomputeTrainCapacity();

        // World querying / gameplay utilities
        TerrainType GetTerrainAt(float x, float z);

        int FindClosestNode(const glm::vec3& p);
        int ChooseTargetStation();

        RailType RailTypeFromTerrain(TerrainType t);
        Mesh* GetMeshForStationType(StationType type);

        int GetRandomStationTypeIndex();
        void SpawnNewStation();
        int PickRandomTargetStation(int fromIndex);
        void SpawnPassengerAtStation(int stationIndex);

        bool ComputeShortestPath(int startNode, int goalNode, std::vector<int>& outSegments);
        void OrientPathFromTrain(std::vector<int>& path);
        void GetPoseBehindTrain(float backOffset, glm::vec3& outPos, float& outHeadingY);

        // Geometry / math helpers
        glm::vec3 GetGroundClickPoint(int mouseX, int mouseY);
        glm::vec3 Lerp(const glm::vec3& a, const glm::vec3& b, float t);

        void RebuildRailCachedData();
        void BuildNodesFromRails();
        void ComputeTerrainBounds();

    private:
        // Terrain
        std::vector<TerrainTile> terrain;
        glm::vec3 terrainCenter = glm::vec3(0.0f);
        float terrainHalfExtent = 50.0f;

        const float groundTopY = 0.05f;      // 0 + 0.1f * 0.5f
        const float stationHalfHeight = 0.4f;
        const float stationCenterY = groundTopY + stationHalfHeight;

        // Rails & graph
        std::vector<RailSegment> rails;

        std::vector<glm::vec3> railNodes;              // graph nodes (positions)
        std::vector<std::vector<int>> nodeAdjSegments; // adjacency by segment index
        std::vector<int> stationNodeIndex;

        int   selectedNodeIndex = -1;    // current "from" node for new edges
        float nodeSnapDistance = 1.5f;   // how close you must click to reuse an existing node

        // Stations & passengers
        std::vector<Station>   stations;
        std::vector<Passenger> passengers;

        // train passengers (indices into passengers)
        std::vector<int> trainPassengers;
        int   trainCapacity = 12;
        const int passengersPerWagon = 6;
        int   maxWagons = 5;

        int   maxPassengersPerStation = 10;
        bool  gameOver = false;

        // station spawning over time (add/remove stations)
        float stationSpawnTimer = 0.0f;
        float stationSpawnIntervalMin = 8.0f;
        float stationSpawnIntervalMax = 15.0f;
        float nextStationSpawnTime = 10.0f;

        // Train state
        Train mainTrain;

        bool  trainIsStopped = false;
        float trainStopTimer = 0.0f;
        float trainStopDuration = 0.0f; // actual duration of current stop (1�2s)
        int   lastStopStation = -1;     // last station where we stopped

        float cameraDistance = 10.0f;

        // Minimap
        bool useMinimapCamera = false;
        glm::mat4 minimapView;
        glm::mat4 minimapProjection;

        // UI / Text
        gfxc::TextRenderer* text = nullptr;
    };
}
