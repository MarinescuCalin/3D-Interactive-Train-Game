#include "lab_m1/tema2/tema2.h"
#include "lab_m1/tema2/mesh_factory.h"

#include <queue>
#include <vector>
#include <string>
#include <iostream>


using namespace std;
using namespace m1;


/*
 *  To find out more about `FrameStart`, `Update`, `FrameEnd`
 *  and the order in which they are called, see `world.cpp`.
 */

static inline glm::mat4 Translate(float tx, float ty, float tz)
{
	glm::mat4 m(1.0f);
	m[3] = glm::vec4(tx, ty, tz, 1.0f);
	return m;
}

static inline glm::mat4 Scale(float sx, float sy, float sz)
{
	glm::mat4 m(1.0f);
	m[0][0] = sx;
	m[1][1] = sy;
	m[2][2] = sz;
	return m;
}

static inline glm::mat4 RotateOZ(float r)
{
	float c = cos(r), s = sin(r);
	glm::mat4 m(1.0f);
	m[0][0] = c; m[1][0] = -s;
	m[0][1] = s; m[1][1] = c;
	return m;
}

static inline glm::mat4 RotateOY(float r)
{
	float c = cos(r), s = sin(r);
	glm::mat4 m(1.0f);
	m[0][0] = c; m[2][0] = s;
	m[0][2] = -s; m[2][2] = c;
	return m;
}

static inline glm::mat4 RotateOX(float r)
{
	float c = cos(r), s = sin(r);
	glm::mat4 m(1.0f);
	m[1][1] = c; m[2][1] = -s;
	m[1][2] = s; m[2][2] = c;
	return m;
}

Tema2::Tema2()
{
}


Tema2::~Tema2()
{
}



void Tema2::Init()
{
	{
		Mesh* mesh = new Mesh("box");
		mesh->LoadMesh(PATH_JOIN(window->props.selfDir, RESOURCE_PATH::MODELS, "primitives"), "box.obj");
		meshes[mesh->GetMeshID()] = mesh;

		mesh = new Mesh("sphere");
		mesh->LoadMesh(PATH_JOIN(window->props.selfDir, RESOURCE_PATH::MODELS, "primitives"), "sphere.obj");
		meshes[mesh->GetMeshID()] = mesh;

		mesh = MeshFactory::CreateCylinder("cylinder", 1.0f, 1.0f, 32);
		meshes[mesh->GetMeshID()] = mesh;

		mesh = MeshFactory::CreateCone("cone", 1.0f, 1.2f);
		meshes[mesh->GetMeshID()] = mesh;
	}

	{
		Shader* shader = new Shader("ColorShader");
		shader->AddShader(PATH_JOIN(window->props.selfDir, SOURCE_PATH::M1, "tema2", "shaders", "VertexSimpleColor.glsl"), GL_VERTEX_SHADER);
		shader->AddShader(PATH_JOIN(window->props.selfDir, SOURCE_PATH::M1, "tema2", "shaders", "FragmentSimpleColor.glsl"), GL_FRAGMENT_SHADER);
		shader->CreateAndLink();
		shaders[shader->GetName()] = shader;
	}

	const int N = 8;
	const float tileSize = 5.0f;

	for (int i = -N; i <= N; i++) {
		for (int j = -N; j <= N; j++) {
			TerrainTile tile;
			tile.position = glm::vec3(i * tileSize, 0, j * tileSize);
			tile.size = tileSize;

			float dist = sqrtf((float)(i * i + j * j));

			if (j == 0 || j == -1) {
				tile.type = TerrainType::Water;
			}
			else if ((i >= 4 && i <= 8 && j >= -2 && j <= 3) || dist > 11.0f) {
				tile.type = TerrainType::Mountain;
			}
			else {
				tile.type = TerrainType::Plain;
			}

			terrain.push_back(tile);
		}
	}

	rails.clear();

	auto addRail = [this](glm::vec3 a, glm::vec3 b, RailType type) {
		RailSegment seg;
		seg.start = a;
		seg.end = b;
		seg.type = type;
		rails.push_back(seg);
		};

	glm::vec3 A(-30, stationCenterY, -20);
	glm::vec3 B(-10, stationCenterY, -20);
	glm::vec3 C(10, stationCenterY, -20);
	glm::vec3 D(20, stationCenterY, -10);
	glm::vec3 E(20, stationCenterY, 10);
	glm::vec3 F(10, stationCenterY, 20);
	glm::vec3 G(-10, stationCenterY, 20);
	glm::vec3 H(-30, stationCenterY, 10);
	glm::vec3 I(-30, stationCenterY, -10);
	glm::vec3 J(-30, stationCenterY, -20);


	addRail(A, B, RailType::Surface);
	addRail(B, C, RailType::Surface);
	addRail(C, D, RailType::Tunnel);
	addRail(D, E, RailType::Bridge);
	addRail(E, F, RailType::Surface);
	addRail(F, G, RailType::Surface);
	addRail(G, H, RailType::Tunnel);
	addRail(H, I, RailType::Bridge);
	addRail(I, J, RailType::Surface);


	for (int i = 0; i < (int)rails.size(); i++) {
		rails[i].nextSegments.clear();
		int next = (i + 1) % rails.size();
		rails[i].nextSegments.push_back(next);
	}

	for (auto& r : rails)
	{
		glm::vec3 mid = 0.5f * (r.start + r.end);
		TerrainType ground = GetTerrainAt(mid.x, mid.z);
		r.type = RailTypeFromTerrain(ground);
	}

	RebuildRailCachedData();
	BuildNodesFromRails();

	stations.clear();

	stations.push_back({
		A,
		StationType::Cube
		});

	stations.push_back({
		C,
		StationType::Sphere
		});

	stations.push_back({
		F,
		StationType::Pyramid
		});

	stations.push_back({
		H,
		StationType::Cube
		});

	stationNodeIndex.resize(stations.size());
	for (int i = 0; i < (int)stations.size(); ++i)
	{
		stationNodeIndex[i] = FindClosestNode(stations[i].position);
	}

	mainTrain.currentSegment = 0;
	mainTrain.segmentT = 0.0f;
	mainTrain.pathSegments.clear();
	mainTrain.pathStep = 0;
	mainTrain.currentNode = rails[0].startNode;
	mainTrain.speed = 5.0f;
	mainTrain.wagonCount = 2;

	mainTrain.position = rails[0].start;

	{
		glm::vec3 dir0 = glm::normalize(rails[0].end - rails[0].start);
		mainTrain.headingY = atan2(-dir0.z, dir0.x);
	}

	RecomputeTrainCapacity();
	gameOver = false;

	stationSpawnTimer = 0.0f;
	float range = stationSpawnIntervalMax - stationSpawnIntervalMin;
	nextStationSpawnTime = stationSpawnIntervalMin +
		static_cast<float>(rand()) / RAND_MAX * range;


	ComputeTerrainBounds();

	glm::ivec2 res = window->GetResolution();

	text = new gfxc::TextRenderer(window->props.selfDir, res.x, res.y);

	text->Load(PATH_JOIN(window->props.selfDir, RESOURCE_PATH::FONTS, "Hack-Bold.ttf"), 18);
}

void Tema2::RecomputeTrainCapacity()
{
	trainCapacity = mainTrain.wagonCount * passengersPerWagon;
}

void Tema2::AddWagon()
{
	if (mainTrain.wagonCount >= maxWagons)
		return;

	mainTrain.wagonCount++;
	RecomputeTrainCapacity();
}

void Tema2::RenderGameOverScreen()
{
	if (!text) return;

	glm::ivec2 res = window->GetResolution();

	std::string title = "GAME OVER";
	std::string reason = "A station has become overcrowded!";
	std::string hint = "Press ESC to quit or R to restart";

	float cx = res.x * 0.5f;

	float titleScale = 2.0f;
	float textScale = 1.0f;

	text->RenderText(title,
		cx - 200.0f,
		res.y * 0.6f,
		titleScale,
		glm::vec3(1.0f, 0.0f, 0.0f));

	text->RenderText(reason,
		cx - 250.0f,
		res.y * 0.5f,
		textScale,
		glm::vec3(1.0f, 1.0f, 1.0f));

	text->RenderText(hint,
		cx - 260.0f,
		res.y * 0.4f,
		textScale,
		glm::vec3(1.0f, 1.0f, 0.0f));
}

void Tema2::ComputeTerrainBounds()
{
	if (terrain.empty())
		return;

	float minX = 1e9f, maxX = -1e9f;
	float minZ = 1e9f, maxZ = -1e9f;

	for (const auto& tile : terrain)
	{
		float half = tile.size * 0.5f;

		float tileMinX = tile.position.x - half;
		float tileMaxX = tile.position.x + half;
		float tileMinZ = tile.position.z - half;
		float tileMaxZ = tile.position.z + half;

		if (tileMinX < minX) minX = tileMinX;
		if (tileMaxX > maxX) maxX = tileMaxX;
		if (tileMinZ < minZ) minZ = tileMinZ;
		if (tileMaxZ > maxZ) maxZ = tileMaxZ;
	}

	terrainCenter = glm::vec3(
		0.5f * (minX + maxX),
		stationCenterY,
		0.5f * (minZ + maxZ)
	);

	float sizeX = maxX - minX;
	float sizeZ = maxZ - minZ;
	terrainHalfExtent = 0.5f * std::max(sizeX, sizeZ);

	terrainHalfExtent += 2.0f;
}

glm::vec3 Tema2::GetGroundClickPoint(int mouseX, int mouseY)
{
	glm::ivec2 res = window->GetResolution();

	// NDC coordinates
	float x = 2.0f * mouseX / res.x - 1.0f;
	float y = 1.0f - 2.0f * mouseY / res.y; // flip Y

	auto* cam = GetSceneCamera();
	glm::mat4 proj = cam->GetProjectionMatrix();
	glm::mat4 view = cam->GetViewMatrix();

	glm::mat4 invVP = glm::inverse(proj * view);

	glm::vec4 ndcNear(x, y, -1.0f, 1.0f);
	glm::vec4 ndcFar(x, y, 1.0f, 1.0f);

	glm::vec4 pNear4 = invVP * ndcNear;
	glm::vec4 pFar4 = invVP * ndcFar;

	pNear4 /= pNear4.w;
	pFar4 /= pFar4.w;

	glm::vec3 rayOrigin = glm::vec3(pNear4);
	glm::vec3 rayDir = glm::normalize(glm::vec3(pFar4 - pNear4));

	// intersect with horizontal plane y = stationCenterY
	float planeY = stationCenterY;
	float denom = rayDir.y;

	float t;
	if (fabs(denom) < 1e-4f)
	{
		// ray parallel to plane: just drop origin vertically
		t = 0.0f;
	}
	else
	{
		t = (planeY - rayOrigin.y) / denom;
		if (t < 0.0f) t = 0.0f;
	}

	glm::vec3 hit = rayOrigin + t * rayDir;
	hit.y = planeY;
	return hit;
}

void Tema2::RebuildRailCachedData()
{
	if (rails.empty())
		return;

	for (int i = 0; i < (int)rails.size(); ++i)
	{
		RailSegment& r = rails[i];

		r.length = glm::length(r.end - r.start);

		// simple sequential connectivity for now (train follows creation order)
		r.nextSegments.clear();
		int next = (i + 1) % rails.size();
		r.nextSegments.push_back(next);
	}
}

void Tema2::BuildNodesFromRails()
{
	railNodes.clear();
	nodeAdjSegments.clear();

	auto findOrAddNode = [&](const glm::vec3& p) -> int
		{
			const float eps2 = 0.01f;
			for (int i = 0; i < (int)railNodes.size(); ++i)
			{
				if (glm::length2(railNodes[i] - p) < eps2)
					return i;
			}
			railNodes.push_back(p);
			nodeAdjSegments.emplace_back();
			return (int)railNodes.size() - 1;
		};

	for (int segIndex = 0; segIndex < (int)rails.size(); ++segIndex)
	{
		RailSegment& r = rails[segIndex];

		int sIdx = findOrAddNode(r.start);
		int eIdx = findOrAddNode(r.end);

		r.startNode = sIdx;
		r.endNode = eIdx;
		r.length = glm::length(r.end - r.start);

		nodeAdjSegments[sIdx].push_back(segIndex);
		nodeAdjSegments[eIdx].push_back(segIndex);
	}
}

int Tema2::FindClosestNode(const glm::vec3& p)
{
	int best = -1;
	float bestD2 = 1e9f;
	for (int i = 0; i < (int)railNodes.size(); ++i)
	{
		float d2 = glm::length2(railNodes[i] - p);
		if (d2 < bestD2)
		{
			bestD2 = d2;
			best = i;
		}
	}
	return best;
}

int Tema2::ChooseTargetStation()
{
	if (stations.empty() || railNodes.empty())
		return -1;

	int currentNode = mainTrain.currentNode;
	if (currentNode < 0) return -1;

	float bestScore = 1e30f;
	int bestStation = -1;

	const float alpha = 0.4f;

	for (int i = 0; i < (int)stations.size(); ++i)
	{
		int waiting = (int)stations[i].passengers.size();
		if (waiting == 0)
			continue;

		int node = stationNodeIndex[i];
		if (node < 0) continue;

		if (node == currentNode)
			continue;

		float euclidDist = glm::distance(railNodes[currentNode], railNodes[node]);
		float priority = 1.0f + alpha * waiting;
		float score = euclidDist / priority;

		if (score < bestScore)
		{
			bestScore = score;
			bestStation = i;
		}
	}

	return bestStation;
}

bool Tema2::ComputeShortestPath(int startNode, int goalNode, std::vector<int>& outSegments)
{
	const float INF = 1e30f;
	int n = (int)railNodes.size();
	if (startNode < 0 || goalNode < 0 || startNode >= n || goalNode >= n)
		return false;

	// Decide which segment we are NOT allowed to return on
	int forbiddenSegIndex = -1;
	int forbiddenFromNode = -1;

	if (mainTrain.currentSegment >= 0 && mainTrain.pathSegments.empty())
	{
		// last segment we used
		const RailSegment& lastSeg = rails[mainTrain.currentSegment];

		// If we are exactly at one of its ends, forbid using this segment
		// starting from that node (i.e. no immediate turn-back).
		if (startNode == lastSeg.endNode || startNode == lastSeg.startNode)
		{
			forbiddenSegIndex = mainTrain.currentSegment;
			forbiddenFromNode = startNode;
		}
	}

	// Standard Dijkstra
	std::vector<float> dist(n, INF);
	std::vector<int>   prevNode(n, -1);
	std::vector<int>   prevSeg(n, -1);

	using NodeQ = std::pair<float, int>;
	std::priority_queue<NodeQ, std::vector<NodeQ>, std::greater<NodeQ>> pq;

	dist[startNode] = 0.0f;
	pq.push({ 0.0f, startNode });

	while (!pq.empty())
	{
		auto [d, u] = pq.top();
		pq.pop();
		if (d != dist[u]) continue;
		if (u == goalNode) break;

		for (int segIndex : nodeAdjSegments[u])
		{
			// skip immediate turn-back on the last segment
			if (segIndex == forbiddenSegIndex && u == forbiddenFromNode)
			{
				continue; // don't go back on the same rail
			}

			const RailSegment& seg = rails[segIndex];
			int v = (seg.startNode == u) ? seg.endNode : seg.startNode;
			float w = seg.length;

			if (dist[v] > d + w)
			{
				dist[v] = d + w;
				prevNode[v] = u;
				prevSeg[v] = segIndex;
				pq.push({ dist[v], v });
			}
		}
	}

	if (dist[goalNode] == INF)
		return false;

	outSegments.clear();
	int cur = goalNode;
	while (cur != startNode)
	{
		int s = prevSeg[cur];
		outSegments.push_back(s);
		cur = prevNode[cur];
	}
	std::reverse(outSegments.begin(), outSegments.end());
	return true;
}

void Tema2::UpdateTrainMovement(float dt)
{

	if (mainTrain.pathSegments.empty())
		return;

	int segIdx = mainTrain.pathSegments[mainTrain.pathStep];
	const RailSegment* seg = &rails[segIdx];

	float segLen = seg->length;
	if (segLen < 1e-4f) return;

	float distOnSeg = mainTrain.segmentT * segLen;
	distOnSeg += mainTrain.speed * dt;

	while (distOnSeg > segLen && mainTrain.pathStep + 1 < (int)mainTrain.pathSegments.size())
	{
		distOnSeg -= segLen;
		mainTrain.pathStep++;

		segIdx = mainTrain.pathSegments[mainTrain.pathStep];
		seg = &rails[segIdx];
		segLen = seg->length;
	}

	if (distOnSeg > segLen && mainTrain.pathStep + 1 >= (int)mainTrain.pathSegments.size())
	{
		mainTrain.segmentT = 1.0f;

		glm::vec3 dir = glm::normalize(seg->end - seg->start);
		mainTrain.position = seg->end;
		mainTrain.headingY = atan2(-dir.z, dir.x);
		mainTrain.currentSegment = segIdx;
		mainTrain.currentNode = seg->endNode;

		mainTrain.pathSegments.clear();
		mainTrain.pathStep = 0;
		mainTrain.segmentT = 0.0f;

		return;
	}

	mainTrain.segmentT = glm::clamp(distOnSeg / segLen, 0.0f, 1.0f);

	glm::vec3 pos = Lerp(seg->start, seg->end, mainTrain.segmentT);
	glm::vec3 dir = glm::normalize(seg->end - seg->start);
	float heading = atan2(-dir.z, dir.x);

	mainTrain.position = pos;
	mainTrain.headingY = heading;
	mainTrain.currentSegment = segIdx;

	if (mainTrain.segmentT >= 1.0f - 1e-4f)
		mainTrain.currentNode = seg->endNode;
	else if (mainTrain.segmentT <= 1e-4f)
		mainTrain.currentNode = seg->startNode;
}

glm::vec3 Tema2::Lerp(const glm::vec3& a, const glm::vec3& b, float t)
{
	return a + t * (b - a);
}

void Tema2::RenderMesh(Mesh* mesh, Shader* shader,
	const glm::mat4& modelMatrix,
	const glm::vec3& color)
{
	RenderMesh(mesh, shader,
		modelMatrix,
		color, 0);
}

void Tema2::RenderMesh(
	Mesh* mesh,
	Shader* shader,
	const glm::mat4& modelMatrix,
	const glm::vec3& color,
	float occupancy)
{
	if (!mesh || !shader || !shader->program)
		return;

	shader->Use();

	glm::mat4 viewMatrix;
	glm::mat4 projectionMatrix;

	if (useMinimapCamera)
	{
		viewMatrix = minimapView;
		projectionMatrix = minimapProjection;
	}
	else
	{
		auto* camera = GetSceneCamera();
		viewMatrix = camera->GetViewMatrix();
		projectionMatrix = camera->GetProjectionMatrix();
	}

	glUniformMatrix4fv(shader->loc_view_matrix, 1, GL_FALSE,
		glm::value_ptr(viewMatrix));
	glUniformMatrix4fv(shader->loc_projection_matrix, 1, GL_FALSE,
		glm::value_ptr(projectionMatrix));
	glUniformMatrix4fv(shader->loc_model_matrix, 1, GL_FALSE,
		glm::value_ptr(modelMatrix));

	GLint loc_color = glGetUniformLocation(shader->program, "object_color");
	if (loc_color != -1) {
		glUniform3fv(loc_color, 1, glm::value_ptr(color));
	}

	GLint loc_occ = glGetUniformLocation(shader->program, "u_occupancy");
	if (loc_occ != -1) {
		glUniform1f(loc_occ, occupancy);
	}

	mesh->Render();
}

void Tema2::RenderTrainMinimap()
{
	glm::vec3 pos = mainTrain.position;

	{
		glm::mat4 model(1.0f);
		model *= Translate(pos.x, stationCenterY + 0.3f, pos.z);
		model *= RotateOY(mainTrain.headingY);
		model *= Scale(3.0f, 0.1f, 1.0f);

		glm::vec3 color(1.0f, 1.0f, 0.0f);
		RenderMesh(meshes["box"], shaders["ColorShader"], model, color);
	}

	{
		glm::mat4 model(1.0f);
		model *= Translate(pos.x, stationCenterY + 0.35f, pos.z);
		model *= RotateOY(mainTrain.headingY);
		model *= Translate(1.8f, 0.0f, 0.0f);
		model *= Scale(0.8f, 0.1f, 1.2f);

		glm::vec3 color(1.0f, 0.0f, 0.0f);
		RenderMesh(meshes["box"], shaders["ColorShader"], model, color);
	}
}

void Tema2::RenderMiniMap()
{
	glm::ivec2 res = window->GetResolution();

	int miniSize = res.y / 2;
	int miniX = res.x - miniSize - 10;
	int miniY = 10;

	glViewport(miniX, miniY, miniSize, miniSize);

	glClear(GL_DEPTH_BUFFER_BIT);

	glm::vec3 center = terrainCenter;
	glm::vec3 eye = center + glm::vec3(0.0f, 40.0f, 0.0f);
	glm::vec3 target = center;
	glm::vec3 up(0.0f, 0.0f, -1.0f);

	minimapView = glm::lookAt(eye, target, up);

	float halfExtent = terrainHalfExtent;
	minimapProjection = glm::ortho(
		-halfExtent, halfExtent,
		-halfExtent, halfExtent,
		0.1f, 200.0f
	);

	useMinimapCamera = true;

	RenderRails();
	RenderStations();
	RenderTrainMinimap();
	RenderPassengers();

	useMinimapCamera = false;
	glViewport(0, 0, res.x, res.y);

}

void Tema2::FrameStart()
{
	// Clears the color buffer (using the previously set color) and depth buffer
	glClearColor(0, 0, 0, 1);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}

void Tema2::RenderRailNodes()
{
	if (railNodes.empty())
		return;

	for (int i = 0; i < (int)railNodes.size(); ++i)
	{
		glm::vec3 p = railNodes[i];

		glm::mat4 model = glm::mat4(1);
		// small offset above ground so it doesn’t clip
		model *= Translate(p.x, p.y + 0.15f, p.z);

		bool isSelected = (i == selectedNodeIndex);

		// make selected node bigger and with a different color
		float s = isSelected ? 0.7f : 0.4f;
		model *= Scale(s, s, s);

		glm::vec3 color;
		if (isSelected)
		{
			// selected node: bright yellow
			color = glm::vec3(1.0f, 1.0f, 0.0f);
		}
		else
		{
			// normal node: light blue
			color = glm::vec3(0.2f, 0.6f, 1.0f);
		}

		RenderMesh(meshes["sphere"], shaders["ColorShader"], model, color);
	}
}

void Tema2::UpdateSpawns(float dt)
{
	// station spawning over time
	stationSpawnTimer += dt;
	if (stationSpawnTimer >= nextStationSpawnTime) {
		SpawnNewStation();
	}

	// passenger spawning per station
	for (int i = 0; i < (int)stations.size(); i++) {
		Station& st = stations[i];
		st.spawnTimer += dt;

		if (st.spawnTimer >= st.spawnInterval) {
			st.spawnTimer = 0.0f;
			SpawnPassengerAtStation(i);

			// check game over (too crowded)
			if ((int)st.passengers.size() >= maxPassengersPerStation) {
				gameOver = true;
			}
		}
	}
}

void Tema2::HandleStationsAndPassengers(float dt)
{
	// after computing mainTrain.position and mainTrain.headingY
	glm::vec3 trainPos = mainTrain.position;
	float stationRadius = 2.0f;

	// detect interaction with stations
	bool nearAnyStation = false;
	int  activeStationIndex = -1;
	bool activeStationHasInteraction = false;

	for (int i = 0; i < (int)stations.size(); i++)
	{
		Station& st = stations[i];

		float dist = glm::distance(trainPos, st.position);
		if (dist < stationRadius)
		{
			nearAnyStation = true;

			// check if we CAN drop or pick
			bool canDrop = false;
			for (int idx = 0; idx < (int)trainPassengers.size(); idx++)
			{
				int pIndex = trainPassengers[idx];
				Passenger& p = passengers[pIndex];
				if (p.targetStation == i) {
					canDrop = true;
					break;
				}
			}

			bool canPickup = false;
			if ((int)trainPassengers.size() < trainCapacity)
			{
				for (int idx = 0; idx < (int)st.passengers.size(); idx++)
				{
					int pIndex = st.passengers[idx];
					Passenger& p = passengers[pIndex];
					if (p.state == PassengerState::Waiting) {
						canPickup = true;
						break;
					}
				}
			}

			bool hasInteraction = canDrop || canPickup;

			if (hasInteraction)
			{
				activeStationIndex = i;
				activeStationHasInteraction = true;

				// DROP OFF
				int droppedCount = 0;
				for (int idx = (int)trainPassengers.size() - 1; idx >= 0; --idx)
				{
					int pIndex = trainPassengers[idx];
					Passenger& p = passengers[pIndex];

					if (p.targetStation == i) {
						p.state = PassengerState::Arrived;
						trainPassengers.erase(trainPassengers.begin() + idx);
						droppedCount++;
					}
				}

				// PICK UP
				for (int idx = (int)st.passengers.size() - 1; idx >= 0; --idx)
				{
					if ((int)trainPassengers.size() >= trainCapacity)
						break;

					int pIndex = st.passengers[idx];
					Passenger& p = passengers[pIndex];
					if (p.state != PassengerState::Waiting)
						continue;

					p.state = PassengerState::OnTrain;
					trainPassengers.push_back(pIndex);
					st.passengers.erase(st.passengers.begin() + idx);
				}
			}

			// we consider only the first matching station (no overlap)
			break;
		}
	}

	// handle stop logic AFTER processing passengers
	if (activeStationHasInteraction)
	{
		// if we are at a new station or not currently stopped, start/refresh a stop
		if (!trainIsStopped || lastStopStation != activeStationIndex)
		{
			trainIsStopped = true;
			trainStopTimer = 0.0f;
			lastStopStation = activeStationIndex;

			// random duration between 1 and 2 seconds
			float t = static_cast<float>(rand()) / RAND_MAX; // 0..1
			trainStopDuration = 1.0f + t * 1.0f;             // 1..2
		}
	}
	else
	{
		// we left any station area; next time we enter we can stop again
		if (!nearAnyStation) {
			lastStopStation = -1;
		}
	}

	// advance stop timer if we are stopped
	if (trainIsStopped)
	{
		trainStopTimer += dt;
		if (trainStopTimer >= trainStopDuration)
		{
			trainIsStopped = false;
		}
	}
}

void Tema2::UpdateTrainAI(float dt)
{
	if (!trainIsStopped && mainTrain.pathSegments.empty())
	{
		mainTrain.currentNode = FindClosestNode(mainTrain.position);

		int targetStation = ChooseTargetStation();
		if (targetStation != -1)
		{
			int startNode = mainTrain.currentNode;
			int goalNode = stationNodeIndex[targetStation];

			std::vector<int> path;
			if (ComputeShortestPath(startNode, goalNode, path))
			{
				OrientPathFromTrain(path);

				mainTrain.pathSegments = path;
				mainTrain.pathStep = 0;
				mainTrain.segmentT = 0.0f;

				if (!mainTrain.pathSegments.empty())
					mainTrain.currentSegment = mainTrain.pathSegments[0];
			}

		}
	}
}

void Tema2::RenderScene()
{
	RenderTerrain();
	RenderRails();
	RenderRailNodes();
	RenderStations();
	RenderPassengers();
	RenderTrain(mainTrain);
}

Tema2::TerrainType Tema2::GetTerrainAt(float x, float z)
{
	for (const auto& tile : terrain)
	{
		float half = tile.size * 0.5f;

		bool insideX = (x >= tile.position.x - half) && (x <= tile.position.x + half);
		bool insideZ = (z >= tile.position.z - half) && (z <= tile.position.z + half);

		if (insideX && insideZ)
		{
			return tile.type;
		}
	}

	// fallback
	return TerrainType::Plain;
}

void Tema2::GetPoseBehindTrain(float backOffset, glm::vec3& outPos, float& outHeadingY)
{
	// If we have no path, just fall back to locomotive pose
	if (mainTrain.pathSegments.empty())
	{
		outHeadingY = mainTrain.headingY;

		glm::vec3 fwd(
			cos(mainTrain.headingY),
			0.0f,
			-sin(mainTrain.headingY)
		);

		outPos = mainTrain.position - fwd * backOffset;
		return;
	}

	// Start from the locomotive’s current segment and position on that segment
	int step = mainTrain.pathStep;
	int segIdx = mainTrain.pathSegments[step];
	const RailSegment* seg = &rails[segIdx];

	float segLen = seg->length;
	float distOnSeg = mainTrain.segmentT * segLen;

	float remaining = backOffset;

	// Walk backwards along the path, segment by segment
	while (remaining > distOnSeg && step > 0)
	{
		remaining -= distOnSeg;
		step--;

		segIdx = mainTrain.pathSegments[step];
		seg = &rails[segIdx];
		segLen = seg->length;
		distOnSeg = segLen;   // we are now at the end of the previous segment
	}

	// Now we are somewhere on this segment, at distance (distOnSeg - remaining) from its start
	float t = (distOnSeg - remaining) / segLen;
	t = glm::clamp(t, 0.0f, 1.0f);

	glm::vec3 dir = glm::normalize(seg->end - seg->start);
	outPos = Lerp(seg->start, seg->end, t);
	outHeadingY = atan2(-dir.z, dir.x);
}

RailType Tema2::RailTypeFromTerrain(TerrainType t)
{
	switch (t)
	{
	case TerrainType::Plain:    return RailType::Surface; // normal
	case TerrainType::Water:    return RailType::Bridge;
	case TerrainType::Mountain: return RailType::Tunnel;
	default:                    return RailType::Surface;
	}
}

int Tema2::GetRandomStationTypeIndex()
{
	// based on your StationType enum
	int typesCount = 3; // Cube, Sphere, Pyramid (adjust if you add more)
	return rand() % typesCount;
}

void Tema2::SpawnNewStation()
{
	float x = (rand() % 40) - 20.0f;
	float z = (rand() % 40) - 20.0f;

	const float groundTopY = 0.05f;
	const float stationHalfHeight = 0.4f;
	const float stationCenterY = groundTopY + stationHalfHeight;

	Station s;
	s.position = glm::vec3(x, stationCenterY, z);
	s.type = static_cast<StationType>(GetRandomStationTypeIndex());
	s.spawnTimer = 0.0f;
	s.spawnInterval = 3.0f + (rand() % 200) / 100.0f; // 3..5s

	stations.push_back(s);

	int newStationIndex = (int)stations.size() - 1;
	int nodeIdx = FindClosestNode(s.position);
	stationNodeIndex.push_back(nodeIdx);

	float range = stationSpawnIntervalMax - stationSpawnIntervalMin;
	nextStationSpawnTime = stationSpawnIntervalMin +
		static_cast<float>(rand()) / RAND_MAX * range;
	stationSpawnTimer = 0.0f;
}

int Tema2::PickRandomTargetStation(int fromIndex)
{
	if (stations.size() <= 1)
		return fromIndex;

	int idx;
	do {
		idx = rand() % stations.size();
	} while (idx == fromIndex);

	return idx;
}

void Tema2::SpawnPassengerAtStation(int stationIndex)
{
	Station& st = stations[stationIndex];

	if ((int)st.passengers.size() >= maxPassengersPerStation)
		return; // already full

	Passenger p;
	p.currentStation = stationIndex;
	p.targetStation = PickRandomTargetStation(stationIndex);
	p.state = PassengerState::Waiting;

	// arrange passengers in a small grid around station
	int idxInStation = (int)st.passengers.size();
	int cols = 4;
	float spacing = 0.3f;

	int row = idxInStation / cols;
	int col = idxInStation % cols;

	p.localOffset = glm::vec3(
		(col - (cols - 1) * 0.5f) * spacing,
		0.0f,
		(row + 1) * spacing
	);

	int globalIndex = (int)passengers.size();
	passengers.push_back(p);
	st.passengers.push_back(globalIndex);
}

void Tema2::RenderTerrain()
{
	for (const auto& tile : terrain)
	{
		glm::mat4 model = glm::mat4(1);
		model *= Translate(tile.position.x, tile.position.y, tile.position.z);
		model *= Scale(tile.size, 0.1f, tile.size);

		glm::vec3 color;
		switch (tile.type)
		{
		case TerrainType::Plain:    color = glm::vec3(203 / 255.f, 252 / 255.f, 171 / 255.f); break;
		case TerrainType::Water:    color = glm::vec3(91 / 255.f, 222 / 255.f, 230 / 255.f); break;
		case TerrainType::Mountain: color = glm::vec3(206 / 255.f, 184 / 255.f, 161 / 255.f); break;
		}

		RenderMesh(meshes["box"], shaders["ColorShader"], model, color);
	}
}

void Tema2::RenderRails()
{
	const float railWidth = 0.25f;
	const float railHeight = 0.1f;

	for (const auto& r : rails)
	{
		glm::vec3 dir = r.end - r.start;
		float length = glm::length(dir);
		glm::vec3 mid = (r.start + r.end) * 0.5f;
		glm::vec3 fwd = glm::normalize(dir);

		float angle = atan2(fwd.x, fwd.z);

		glm::mat4 base = glm::mat4(1);
		base *= Translate(mid.x, mid.y, mid.z);
		base *= RotateOY(angle);

		// 1) Common black plank for ALL rail types – this guarantees continuity
		{
			glm::mat4 model = base;
			model *= Scale(railWidth, railHeight, length);
			RenderMesh(meshes["box"], shaders["ColorShader"], model,
				glm::vec3(0.0f, 0.0f, 0.0f));
		}

		// Extra visual styling per type
		switch (r.type)
		{
		case RailType::Surface:
			// nothing extra, only the black plank
			break;

		case RailType::Bridge:
		{
			const int pieces = 4;
			float pieceLen = length / pieces;

			glm::vec3 colors[2] = {
				glm::vec3(0.8f, 0.8f, 0.2f),
				glm::vec3(0.3f, 0.3f, 0.3f)
			};

			for (int i = 0; i < pieces; i++)
			{
				float zCenter = -length / 2.0f + (i + 0.5f) * pieceLen;

				glm::mat4 model = base;
				model *= Translate(0.0f, railHeight * 1.5f, zCenter);
				model *= Scale(railWidth * 1.5f, railHeight * 1.5f, pieceLen);

				glm::vec3 col = colors[i % 2];
				RenderMesh(meshes["box"], shaders["ColorShader"], model, col);
			}
			break;
		}

		case RailType::Tunnel:
		{
			const int pieces = 4;

			float totalWidth = 1.2f;
			float pieceWidth = totalWidth / pieces;
			float halfW = totalWidth / 2.0f;

			glm::vec3 colors[2] = {
				glm::vec3(0.15f, 0.15f, 0.15f),
				glm::vec3(0.4f, 0.4f, 0.4f)
			};

			// transversal pieces across X, but spanning FULL segment length in Z
			for (int i = 0; i < pieces; i++)
			{
				float xCenter = -halfW + (i + 0.5f) * pieceWidth;

				glm::mat4 model = base;
				model *= Translate(xCenter, railHeight * 2.0f, 0.0f);
				model *= Scale(pieceWidth, railHeight * 2.0f, length);

				glm::vec3 col = colors[i % 2];
				RenderMesh(meshes["box"], shaders["ColorShader"], model, col);
			}
			break;
		}
		}
	}
}

void Tema2::RenderStations()
{
	for (int i = 0; i < (int)stations.size(); i++)
	{
		const Station& s = stations[i];

		glm::mat4 model = glm::mat4(1);
		model *= Translate(s.position.x, s.position.y, s.position.z);

		Mesh* mesh = nullptr;

		switch (s.type) {
		case StationType::Cube:
			mesh = meshes["box"];
			model *= Scale(1.5f, 1.5f, 1.5f);
			break;

		case StationType::Sphere:
			mesh = meshes["sphere"];
			model *= Scale(1.5f, 1.5f, 1.5f);
			break;

		case StationType::Pyramid:
			mesh = meshes["cone"];
			model *= Scale(1.5f, 1.5f, 1.5f);
			break;
		}

		if (mesh)
		{
			float occ = 0.0f;
			if (maxPassengersPerStation > 0)
			{
				occ = (float)s.passengers.size() / (float)maxPassengersPerStation;
				occ = glm::clamp(occ, 0.0f, 1.0f);
			}

			glm::vec3 baseColor(0, 1, 0);
			RenderMesh(mesh, shaders["ColorShader"], model, baseColor, occ);
		}
	}
}

Mesh* Tema2::GetMeshForStationType(StationType type)
{
	switch (type)
	{
	case StationType::Cube:    return meshes["box"];
	case StationType::Sphere:  return meshes["sphere"];
	case StationType::Pyramid: return meshes["cone"];
	default:                   return meshes["box"];
	}
}

void Tema2::RenderPassengers()
{
	glm::vec3 passengerColor(0.7f, 0.2f, 1.0f);

	// how high above the station center to draw waiting passengers
	const float stationVisualHalfHeight = 0.6f;
	const float passengerHalfHeight = 0.15f;
	const float margin = 0.1f;
	const float passengerStationYOffset =
		stationVisualHalfHeight + passengerHalfHeight + margin; 

	// waiting passengers: draw at stations
	for (int sIdx = 0; sIdx < (int)stations.size(); sIdx++)
	{
		const Station& st = stations[sIdx];

		for (int pIndex : st.passengers)
		{
			const Passenger& p = passengers[pIndex];
			if (p.state != PassengerState::Waiting)
				continue;

			const Station& targetSt = stations[p.targetStation];
			Mesh* mesh = GetMeshForStationType(targetSt.type);
			if (!mesh) continue;

			glm::mat4 model = glm::mat4(1);
			model *= Translate(st.position.x,
				st.position.y + passengerStationYOffset,
				st.position.z);
			model *= Translate(p.localOffset.x, p.localOffset.y, p.localOffset.z);
			model *= Scale(0.2f, 0.2f, 0.2f);

			RenderMesh(mesh, shaders["ColorShader"], model, passengerColor);
		}
	}

	// passengers ON TRAIN – draw on top of locomotive roof
	// passengers ON TRAIN – draw on top of wagons, not locomotive
	if (!trainPassengers.empty() && mainTrain.wagonCount > 0)
	{
		// must match the distances used in RenderTrain()
		float wagonOffsetDist = 4.0f;
		float wagonSpacingDist = 4.0f;

		int totalPassengers = (int)trainPassengers.size();
		int pIdxGlobal = 0;

		for (int w = 0; w < mainTrain.wagonCount && pIdxGlobal < totalPassengers; ++w)
		{
			float backOffset = wagonOffsetDist + w * wagonSpacingDist;

			glm::vec3 wagonPos;
			float wagonHeading;
			GetPoseBehindTrain(backOffset, wagonPos, wagonHeading);

			glm::mat4 wagonBase = glm::mat4(1);
			wagonBase *= Translate(wagonPos.x, wagonPos.y, wagonPos.z);
			wagonBase *= RotateOY(wagonHeading);

			// simple grid on the roof of this wagon
			int   cols = 3;
			int   maxRows = 2;           // up to 6 passengers per wagon
			float spacingX = 0.6f;
			float spacingZ = 0.35f;
			float yOff = 2.0f;        // height above wagon center

			for (int row = 0; row < maxRows && pIdxGlobal < totalPassengers; ++row)
			{
				for (int col = 0; col < cols && pIdxGlobal < totalPassengers; ++col)
				{
					int passengerGlobalIndex = trainPassengers[pIdxGlobal++];
					const Passenger& p = passengers[passengerGlobalIndex];

					if (p.state != PassengerState::OnTrain)
						continue;

					const Station& targetSt = stations[p.targetStation];

					Mesh* mesh = GetMeshForStationType(targetSt.type);
					if (!mesh) continue;

					float xOff = (col - (cols - 1) * 0.5f) * spacingX;
					float zOff = -0.2f + row * spacingZ;

					glm::mat4 model = wagonBase;
					model *= Translate(xOff, yOff, zOff);
					model *= Scale(0.2f, 0.2f, 0.2f);

					RenderMesh(mesh, shaders["ColorShader"], model, passengerColor);
				}
			}
		}
	}
}

void Tema2::RenderTrain(const Train& train)
{
	glm::vec3 pos = train.position;

	// base: move to rail position, then orient along rail
	glm::mat4 base = glm::mat4(1);
	base *= Translate(pos.x, pos.y, pos.z);
	base *= RotateOY(train.headingY);

	// LOCOMOTIVE (same style as before)
	{
		glm::mat4 model = base;
		model *= Translate(0.0f, 0.25f, 0.0f);
		model *= Scale(4.0f, 0.12f, 0.6f);
		RenderMesh(meshes["box"], shaders["ColorShader"], model,
			glm::vec3(1.0f, 0.9f, 0.0f));   // yellow
	}

	{
		glm::mat4 model = base;
		model *= Translate(-1.3f, 0.9f, 0.0f);
		model *= Scale(1.6f, 1.6f, 0.8f);
		RenderMesh(meshes["box"], shaders["ColorShader"], model,
			glm::vec3(0.0f, 1.0f, 0.0f));   // green
	}

	{
		glm::mat4 model = base;
		model *= Translate(0.9f, 0.7f, 0.0f);
		model *= Scale(2.6f, 1.0f, 0.8f);
		RenderMesh(meshes["box"], shaders["ColorShader"], model,
			glm::vec3(0.0f, 0.0f, 1.0f));   // blue
	}

	{
		glm::mat4 model = base;
		model *= Translate(2.4f, 0.7f, 0.0f);
		model *= Scale(0.3f, 0.4f, 0.4f);
		RenderMesh(meshes["box"], shaders["ColorShader"], model,
			glm::vec3(1.0f, 0.0f, 0.7f));   // magenta
	}

	glm::vec3 wheelColor(1.0f, 0.0f, 0.0f);   // red
	float locoWheelXs[] = { -1.8f, -1.1f, -0.4f, 0.3f, 1.0f, 1.7f };
	float locoWheelY = 0.05f;
	float locoWheelZ = 0.45f;

	for (float x : locoWheelXs)
	{
		// right
		{
			glm::mat4 model = base;
			model *= Translate(x, locoWheelY, locoWheelZ);
			model *= RotateOX(glm::radians(90.0f));
			model *= Scale(0.35f, 0.35f, 0.12f);
			RenderMesh(meshes["cylinder"], shaders["ColorShader"], model, wheelColor);
		}
		// left
		{
			glm::mat4 model = base;
			model *= Translate(x, locoWheelY, -locoWheelZ);
			model *= RotateOX(glm::radians(90.0f));
			model *= Scale(0.35f, 0.35f, 0.12f);
			RenderMesh(meshes["cylinder"], shaders["ColorShader"], model, wheelColor);
		}
	}

	// WAGONS
	float wagonOffsetDist = 4.0f;
	float wagonSpacingDist = 4.0f;

	for (int w = 0; w < train.wagonCount; ++w)
	{
		float backOffset = wagonOffsetDist + w * wagonSpacingDist;

		glm::vec3 wagonPos;
		float wagonHeading;
		GetPoseBehindTrain(backOffset, wagonPos, wagonHeading);

		glm::mat4 wagonBase = glm::mat4(1);
		wagonBase *= Translate(wagonPos.x, wagonPos.y, wagonPos.z);
		wagonBase *= RotateOY(wagonHeading);

		{
			glm::mat4 model = wagonBase;
			model *= Translate(0.0f, 0.25f, 0.0f);
			model *= Scale(3.0f, 0.12f, 0.6f);
			RenderMesh(meshes["box"], shaders["ColorShader"], model, glm::vec3(1.0f, 0.9f, 0.0f));
		}

		{
			glm::mat4 model = wagonBase;
			model *= Translate(0.0f, 0.9f, 0.0f);
			model *= Scale(2.8f, 1.6f, 0.8f);
			RenderMesh(meshes["box"], shaders["ColorShader"], model, glm::vec3(0.0f, 1.0f, 0.0f));
		}

		float wx = 1.3f, wy = 0.05f, wz = 0.45f;
		glm::vec3 wheelColor(1, 0, 0);

		auto drawWheel = [&](float x, float z)
			{
				glm::mat4 m = wagonBase;
				m *= Translate(x, wy, z);
				m *= RotateOX(glm::radians(90.0f));
				m *= Scale(0.35f, 0.35f, 0.12f);
				RenderMesh(meshes["cylinder"], shaders["ColorShader"], m, wheelColor);
			};

		drawWheel(+wx, +wz);
		drawWheel(+wx, -wz);
		drawWheel(-wx, +wz);
		drawWheel(-wx, -wz);
	}
}

void Tema2::OrientPathFromTrain(std::vector<int>& path)
{
	if (path.empty()) return;

	glm::vec3 expectedPos = mainTrain.position;

	for (int k = 0; k < (int)path.size(); ++k)
	{
		int segIndex = path[k];
		RailSegment& seg = rails[segIndex];

		float dStart2 = glm::length2(seg.start - expectedPos);
		float dEnd2 = glm::length2(seg.end - expectedPos);

		if (dEnd2 < dStart2)
		{
			std::swap(seg.start, seg.end);
			std::swap(seg.startNode, seg.endNode);
		}

		expectedPos = seg.end;
	}
}

void Tema2::Update(float deltaTimeSeconds)
{
	// viewport + clear
	glm::ivec2 resolution = window->GetResolution();
	glViewport(0, 0, resolution.x, resolution.y);
	glClearColor(0.74f, 0.92f, 1.0f, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	// If the game is over, freeze logic and just render final state + overlay
	if (gameOver)
	{
		RenderScene();
		RenderMiniMap();
		RenderGameOverScreen();
		return;
	}

	UpdateSpawns(deltaTimeSeconds);


	// train movement (no AI decisions here, just physically move)
	if (!rails.empty() && !trainIsStopped) {
		UpdateTrainMovement(deltaTimeSeconds);
	}

	HandleStationsAndPassengers(deltaTimeSeconds);
	UpdateTrainAI(deltaTimeSeconds);

	RenderScene();
	RenderMiniMap();
}

void Tema2::FrameEnd()
{
}


/*
 *  These are callback functions. To find more about callbacks and
 *  how they behave, see `input_controller.h`.
 */


void Tema2::OnInputUpdate(float deltaTime, int mods)
{
	// TODO(student): Add transformation logic

}


void Tema2::OnKeyPress(int key, int mods)
{
	// Add wagons with V (vagon). Change key if you prefer.
	if (key == GLFW_KEY_V && !gameOver)
	{
		AddWagon();
	}

	// restart on R after game over
	if (key == GLFW_KEY_R && gameOver)
	{
		// simple restart: clear dynamic containers and re-init gameplay
		rails.clear();
		railNodes.clear();
		nodeAdjSegments.clear();
		stations.clear();
		passengers.clear();
		trainPassengers.clear();
		stationNodeIndex.clear();

		gameOver = false;
		Init(); // rebuild world; ok if meshes/shaders get recreated in this lab context
	}
}


void Tema2::OnKeyRelease(int key, int mods)
{
	// Add key release event
}


void Tema2::OnMouseMove(int mouseX, int mouseY, int deltaX, int deltaY)
{
	// Add mouse move event
}


void Tema2::OnMouseBtnPress(int mouseX, int mouseY, int button, int mods)
{
	if (button != GLFW_MOUSE_BUTTON_RIGHT)
		return;

	// raycast to ground
	glm::vec3 hit = GetGroundClickPoint(mouseX, mouseY);

	// snap to existing node if close enough
	int clickedNode = -1;
	float bestDist2 = nodeSnapDistance * nodeSnapDistance;

	for (int i = 0; i < (int)railNodes.size(); ++i)
	{
		float d2 = glm::length2(railNodes[i] - hit);
		if (d2 < bestDist2)
		{
			bestDist2 = d2;
			clickedNode = i;
		}
	}

	if (clickedNode == -1)
	{
		// create new node
		clickedNode = (int)railNodes.size();
		railNodes.push_back(hit);
		nodeAdjSegments.emplace_back();
	}

	// if no selected node yet, just set it
	if (selectedNodeIndex < 0)
	{
		selectedNodeIndex = clickedNode;
		return;
	}

	// if clicking another node -> create a new rail segment (edge)
	if (clickedNode != selectedNodeIndex)
	{
		RailSegment seg;
		seg.start = railNodes[selectedNodeIndex];
		seg.end = railNodes[clickedNode];

		glm::vec3 mid = 0.5f * (seg.start + seg.end);
		TerrainType ground = GetTerrainAt(mid.x, mid.z);
		seg.type = RailTypeFromTerrain(ground);

		seg.startNode = selectedNodeIndex;
		seg.endNode = clickedNode;

		seg.length = glm::length(seg.end - seg.start);

		rails.push_back(seg);
		int segIndex = (int)rails.size() - 1;

		nodeAdjSegments[seg.startNode].push_back(segIndex);
		nodeAdjSegments[seg.endNode].push_back(segIndex);

		RebuildRailCachedData();

		selectedNodeIndex = clickedNode;
	}
	else
	{
		// clicked same node again - toggle off selection
		selectedNodeIndex = -1;
	}
}


void Tema2::OnMouseBtnRelease(int mouseX, int mouseY, int button, int mods)
{
	// Add mouse button release event
}


void Tema2::OnMouseScroll(int mouseX, int mouseY, int offsetX, int offsetY)
{
}


void Tema2::OnWindowResize(int width, int height)
{
}
