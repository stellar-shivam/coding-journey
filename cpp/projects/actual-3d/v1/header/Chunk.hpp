#pragma once
#include <vector>

int ChunkSize;
int ChunkDivision;
int WorldSize;
struct BoundingVolume
{
	int i;
	float x, y, z, l, h, b;
};

bool IsPointInBoundingVolume(BoundingVolume bv, vec3 p) {
	if (p.x > bv.x && p.y > bv.y && p.z > bv.z && p.x < bv.x + bv.l && p.y < bv.y + bv.h && p.z < bv.z + bv.b)
		return true;
}

struct Chunk 
{
	vector <int> Trees;
};

Chunk*** chunk;

void CreateChunkSystem(int worldSize, int division) {
	WorldSize = worldSize;
	ChunkSize = worldSize / division;
	ChunkDivision = division;
	int x = ChunkDivision, y = ChunkDivision, z = ChunkDivision;
	chunk = new Chunk * *[x]; 
	for (int i = 0; i < x; ++i) {
		chunk[i] = new Chunk * [y];
		for (int j = 0; j < y; ++j)
		{
			chunk[i][j] = new Chunk[z];
		}
	}
}

void DeleteChunkSystem() {
	int x = ChunkDivision, y = ChunkDivision, z = ChunkDivision;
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

ivec3 GetChunkFromPos(vec3 pos) {
	return floor(pos / vec3(WorldSize) * vec3(ChunkDivision));
}
