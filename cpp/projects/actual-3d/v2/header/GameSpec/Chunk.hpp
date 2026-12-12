#pragma once
#include <vector>
#include <iostream>
#include <thread>
//#include <atomic>

#include "GameSpec/Entity.hpp"
#include "GameCore/Config.hpp"
#include "GameSpec/Terrain.hpp"
#include "GameSpec/FrustumCulling.hpp"
using namespace std;

vec3 ChunkSize;
vec3 ChunkDivision;
vec3 WorldSize;

thread ChunkGenThread;
bool LockChunkGenBuffer = false;
//atomic<bool> ChunkGenThreadDone(true);
vector <ivec3> ChunkGenBuffer;
vector <ivec3> ChunkGenWaitBuffer;

Mesh LandMesh;
MeshInstancedSystem Trees;
MeshInstancedSystem Grass;

const int meshResolution = 16;
float ScalingX;
float ScalingZ;

Frustum frustum;

float GetHeightAtPos(float x, float y) {
	x /= 4.0f;
	y /= 4.0f;
	const int GRID_SIZE = 256;
	float val = 0;
	float freq = 1;
	float amp = 1;

	for (int i = 0; i < 6; i++)
	{
		val += perlin((x) * freq / GRID_SIZE, (y) * freq / GRID_SIZE) * amp;
		freq *= 2;
		amp /= 2;
	}

	// Contrast
	val *= 1.2;

	// Clipping
	if (val > 1.0f)
		val = 1.0f;
	else if (val < -1.0f)
		val = -1.0f;

	val = (val + 1) * 0.5;
	return val * 256 * config.WorldScaleY;
}

vec3 GetNormalAtPos(float x, float y) {
	int xLeft = x - 1;
	int xRight = x + 1;
	int yUp = y - 1;
	int yDown = y + 1;

	float heightL = GetHeightAtPos(xLeft, y);
	float heightR = GetHeightAtPos(xRight, y);
	float heightU = GetHeightAtPos(x, yUp);
	float heightD = GetHeightAtPos(x, yDown); 

	vec3 normal((heightL - heightR) / config.WorldScaleX, 2.0f / config.WorldScaleY, (heightD - heightU) / config.WorldScaleX);

	return glm::normalize(normal);
}


struct Chunk 
{
	vec3 pos;
	int IsNew = 1;
	vector <vec3> trees;
	vector <vec3> grass;
	Mesh terrainMesh;
	float* height;

	void SetHeight(int x, int z, float h) {
		height[z * meshResolution + x] = h;
	}

	float GetHeight(int x, int z) {
		int i = z * meshResolution + x;
		if (i < 0 || i > meshResolution * meshResolution - 1)
			return 0;
		return height[i];
	}

	float GetHeightFromPos(float wx, float wy) {
		float x = (wx - pos.x) / ScalingX;
		float y = (wy - pos.z) / ScalingZ;
		int x1 = x;
		int y1 = y;
		if (x1 < 0 || y1 < 0) return 0.0f;
		int x2 = x1 + 1;
		int y2 = y1 + 1;
		if (x2 > meshResolution - 1) x2 = meshResolution - 1;
		if (y2 > meshResolution - 1) y2 = meshResolution - 1;

		float Q11 = GetHeight(x1, y1);
		float Q21 = GetHeight(x2, y1);
		float Q12 = GetHeight(x1, y2);
		float Q22 = GetHeight(x2, y2);

		float R1 = ((x2 - x) * Q11 + (x - x1) * Q21) / (x2 - x1);
		float R2 = ((x2 - x) * Q12 + (x - x1) * Q22) / (x2 - x1);
		return ((y2 - y) * R1 + (y - y1) * R2) / (y2 - y1);
	}

	void Generate() {
		vec2 randomPos;
		vec3 translatedPos;

		height = new float[meshResolution * meshResolution];

		//Terrain
		terrainMesh.vertices.reserve((meshResolution) * (meshResolution));
		for (int z = 0; z < meshResolution; ++z) {
			for (int x = 0; x < meshResolution; ++x) {
				translatedPos.x = x * ScalingX + pos.x;
				translatedPos.z = z * ScalingZ + pos.z;
				translatedPos.y = GetHeightAtPos(translatedPos.x, translatedPos.z);
				SetHeight(x, z, translatedPos.y);
				terrainMesh.vertices.push_back({ translatedPos,						//Posiiton
					vec2(translatedPos.x / 1024, translatedPos.z / 1024),			//Texture Coords
					vec3(GetNormalAtPos(translatedPos.x, translatedPos.z)) });		//Normal
			}
		}

		GLuint a, b, c, d;
		terrainMesh.indices.reserve((meshResolution - 1) * (meshResolution - 1));
		for (int z = 0; z < meshResolution - 1; ++z)
			for (int x = 0; x < meshResolution - 1; ++x)
			{
				a = z * meshResolution + x;
				b = z * meshResolution + x + 1;
				c = (z + 1) * meshResolution + x + 1;
				d = (z + 1) * meshResolution + x;
				terrainMesh.indices.insert(terrainMesh.indices.end(), {a,b,c,a,c,d});
			}

		trees.clear();
		if(true)
		for (int i = 0; i < 3; ++i) {
			randomPos.x = Random(0.0f, ChunkSize.x);
			randomPos.y = Random(0.0f, ChunkSize.z);
			translatedPos.x = randomPos.x + pos.x;
			translatedPos.z = randomPos.y + pos.z;
			translatedPos.y = GetHeightFromPos(translatedPos.x, translatedPos.z);
			if (translatedPos.y / config.WorldScaleY > 100)
				trees.push_back(translatedPos);
		}
		grass.clear();

		float skip = 2.0f;
		if(config.enableGrass)
		for (int z = 0; z < ChunkSize.z; z += skip) {
			for (int x = 0; x < ChunkSize.x; x += skip) {
				translatedPos.x = pos.x + x;
				translatedPos.z = pos.z + z;
				translatedPos.y = GetHeightFromPos(translatedPos.x, translatedPos.z);
				if(translatedPos.y / config.WorldScaleY > 100)
					grass.push_back(translatedPos);
			}
		}
		IsNew = 0;
	}

	void Render(const int OriginalLOD = 0, ivec3 index = ivec3(-1)) {
		if (pos.z == -9999) return;
		if (IsNew == 1) { //true
			while (LockChunkGenBuffer) {}
			LockChunkGenBuffer = true;
			ChunkGenBuffer.push_back(index);
			LockChunkGenBuffer = false;
			IsNew = 2; //sent to generate
			ChunkGenWaitBuffer.push_back(index);
		}
		else if (IsNew == 0){ //false
			int LOD;
			LOD = (OriginalLOD < Trees.mesh.size()) ? OriginalLOD : Trees.mesh.size() - 1;
			Trees.mesh[LOD].instancePos.insert(Trees.mesh[LOD].instancePos.end(), trees.begin(), trees.end());

			LOD = (OriginalLOD < Grass.mesh.size()) ? OriginalLOD : Grass.mesh.size() - 1;
			Grass.mesh[LOD].instancePos.insert(Grass.mesh[LOD].instancePos.end(), grass.begin(), grass.end());
		
			int sizeOffset = LandMesh.vertices.size();
			LandMesh.vertices.insert(LandMesh.vertices.end(), terrainMesh.vertices.begin(), terrainMesh.vertices.end());
			for (int i = 0; i < terrainMesh.indices.size(); ++i) {
				LandMesh.indices.push_back(terrainMesh.indices[i] + sizeOffset);
			}
		}
	}
};

Chunk*** chunk;
Chunk chunkNull;

void CreateChunkSystem(vec3 worldSize, vec3 division) {
	chunkNull.pos = vec3(-9999);
	WorldSize = worldSize;
	ChunkDivision = division;
	ChunkSize = WorldSize / ChunkDivision;
	ScalingX = ChunkSize.x / (meshResolution - 1);
	ScalingZ = ChunkSize.z / (meshResolution - 1);
	int x = ChunkDivision.x, y = ChunkDivision.y, z = ChunkDivision.z;
	chunk = new Chunk * *[x]; 
	for (int i = 0; i < x; ++i) {
		chunk[i] = new Chunk * [y];
		for (int j = 0; j < y; ++j)
		{
			chunk[i][j] = new Chunk[z];
			for (int k = 0; k < z; ++k)
			{
				chunk[i][j][k].pos = vec3(i,j,k) * ChunkSize;
			}
		}
	}
	LogConsole("Chunk System created " + VecToStr(ChunkDivision));
}

void DeleteChunkSystem() {
	int x = ChunkDivision.x, y = ChunkDivision.y, z = ChunkDivision.z;
	for (int i = 0; i < x; ++i) 
	{
		for (int j = 0; j < y; ++j) 
		{ 
			delete[] chunk[i][j]; 
		} 
		delete[] chunk[i]; 
	} 
	delete[] chunk;
}

bool IsSegementInChunkSystem(ivec3 p) {
	if (p.x > -1 && p.y > -1 && p.z > -1 && p.x < ChunkDivision.x && p.y < ChunkDivision.y && p.z < ChunkDivision.z)
		return true;
	else
		return false;
}

Chunk* GetChunkFromIndex(ivec3 cp) {
	if (IsSegementInChunkSystem(cp)) {
		return &chunk[cp.x][cp.y][cp.z];
	}
	else {
		return &chunkNull;
	}
}

ivec3 GetChunkIndexFromPos(vec3 pos) {
	return floor(pos / WorldSize * ChunkDivision);
}

Chunk* GetChunkFromPos(vec3 pos) {
	ivec3 cp = GetChunkIndexFromPos(pos);
	return GetChunkFromIndex(cp);
}

void UpdateChunk(Chunk* ChunkSelected);

void UpdateChunks(ivec3 baseChunk, int radius) {
	ivec3 currChunk;
	ivec3 index(-radius + 1);
	for (index.x = -radius+1; index.x < radius; ++index.x) {
		for (index.y = -radius+1; index.y < radius; ++index.y) {
			for (index.z = -radius+1; index.z < radius; ++index.z) {
				currChunk = baseChunk + index;
				UpdateChunk(GetChunkFromIndex(currChunk));
			}
		}
	}
}

void RenderChunks(ivec3 baseChunk, int radius) {
	ivec3 currChunk;
	ivec3 index(-radius + 1);
	for (index.x = -radius + 1; index.x < radius; ++index.x) {
		for (index.y = -radius + 1; index.y < radius; ++index.y) {
			for (index.z = -radius + 1; index.z < radius; ++index.z) {
				currChunk = baseChunk + index;
				Chunk* SelectedChunk = GetChunkFromIndex(currChunk);
				if (config.frustumCulling) {
					if (isBoxInFrustum(frustum, SelectedChunk->pos, SelectedChunk->pos + ChunkSize + vec3(0, 256 * config.WorldScaleY, 0)))
						SelectedChunk->Render(abs(index.x) + abs(index.z), currChunk);
				}
				else
					SelectedChunk->Render(abs(index.x) + abs(index.z), currChunk);
			}
		}
	}
}

void GenerateWaitingChunks() {
	int size = ChunkGenWaitBuffer.size();
	bool change = false;
	if (size > 0) {
		Chunk* currChunk = GetChunkFromIndex(ChunkGenWaitBuffer[size - 1]);
		if (currChunk->IsNew == 0) {
			currChunk->Render();
			ChunkGenWaitBuffer.pop_back();
			change = true;
		}
	}
	if (change) {
		Trees.Lock();
		Grass.Lock();
		LandMesh.Lock();
	}
}

void StartChunkGenThread() {
	while (GameRunning) {
		int size = ChunkGenBuffer.size();
		if (size > 0 && !LockChunkGenBuffer) {
			LockChunkGenBuffer = true;
			Chunk* currChunk = GetChunkFromIndex(ChunkGenBuffer[size - 1]);
			ChunkGenBuffer.pop_back();
			LockChunkGenBuffer = false;
			currChunk->Generate();
		}
	}
}