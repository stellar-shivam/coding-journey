#pragma once
#include <SDL2/SDL.h>

SDL_Surface* TerrainHeightMap;
SDL_Surface* TerrainColorMap;
SDL_Surface* TerrainNormalMap;
SDL_Surface* WaterHeightMap;


SDL_Surface* CreateHeightMap(vec2 offset, int width, int height) {
	SDL_Surface* heightMap = SDL_CreateRGBSurfaceWithFormat(0, width, height, 32, SDL_PIXELFORMAT_RGBA32);
	uint8_t* pixels = (uint8_t*)heightMap->pixels;
	const int GRID_SIZE = 256;

	for (int x = 0; x < width; x++)
		for (int y = 0; y < height; y++)
		{
			int index = (y * width + x);
			float val = 0;
			float freq = 1;
			float amp = 1;

			for (int i = 0; i < 6; i++)
			{
				val += perlin((x + offset.x) * freq / GRID_SIZE, (y + offset.y) * freq / GRID_SIZE) * amp;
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
			pixels[(int)y * heightMap->pitch + (int)x * heightMap->format->BytesPerPixel + 0] = val * 255;
		}

	if (!heightMap) {
		LogConsole("Height map not created!");
	}
	return heightMap;
}

//float GetPreciseHeightFromMap(float x, float z, SDL_Surface* map) {
//	if (x >= 0 && x < map->w && z >= 0 && z < map->h){
//		float xt = x - int(x); int x2 = int(x) + 1;
//		float zt = z - int(z); int z2 = int(z) + 1;
//		if (x2 >= map->w) x2--;
//		if (z2 >= map->h) z2--;
//		uint8_t* pixels = (uint8_t*)map->pixels;
//		uint8_t p1 = pixels[(int)z * map->pitch + (int)x * map->format->BytesPerPixel + 0];
//		uint8_t p2 = pixels[(int)z * map->pitch + (int)x2 * map->format->BytesPerPixel + 0];
//		uint8_t pm = p1 + xt * (p2 - p1);
//		uint8_t p3 = pixels[(int)z2 * map->pitch + (int)x * map->format->BytesPerPixel + 0];
//		uint8_t p4 = pixels[(int)z2 * map->pitch + (int)x2 * map->format->BytesPerP ixel + 0];
//		uint8_t pn = p3 + xt * (p4 - p3);
//		return pm + zt * (pn - pm);
//	}
//}

float GetHeightFromMap(float x, float z, SDL_Surface* map) {
	x /= config.WorldScaleX;
	z /= config.WorldScaleX;
	if (x >= 0 && x < map->w && z >= 0 && z < map->h) {
		uint8_t* pixels = (uint8_t*)map->pixels;
		return pixels[(int)z * map->pitch + (int)x * map->format->BytesPerPixel + 0] * config.WorldScaleY;
	}
}

float bilinearInterpolation(float x, float y, SDL_Surface* surface) {
	float wx = (x / config.WorldScaleX);
	float wy = (y / config.WorldScaleX);
	int x1 = (int)wx * config.WorldScaleX;
	int y1 = (int)wy * config.WorldScaleX;
	int x2 = (x1 + 1) * config.WorldScaleX;
	int y2 = (y1 + 1) * config.WorldScaleX;

	float Q11 = GetHeightFromMap(x1, y1, surface);
	float Q21 = GetHeightFromMap(x2, y1, surface);
	float Q12 = GetHeightFromMap(x1, y2, surface);
	float Q22 = GetHeightFromMap(x2, y2, surface);

	float R1 = ((x2 - x) * Q11 + (x - x1) * Q21) / (x2 - x1);
	float R2 = ((x2 - x) * Q12 + (x - x1) * Q22) / (x2 - x1);

	return ((y2 - y) * R1 + (y - y1) * R2) / (y2 - y1);
}

float GetPreciseHeightFromMap(float wx, float wz, SDL_Surface* map) {
	int meshResolution = config.WorldResolution;
	float ScalingX = (map->w / meshResolution) * config.WorldScaleX,
		ScalingZ = (map->h / meshResolution) * config.WorldScaleX,
		ScalingY = config.WorldScaleY;

	// [0, 10240]            -> [0,1]             -> [0, 900]           ->[0, 9]                   ->[0,900]fixed       ->[0,10240]fixed
	float x0 = int(((wx / config.WorldScaleX) / map->w) * meshResolution) * ScalingX; // (map->w / meshResolution)) * (map->w / meshResolution)) * ScalingX;
	float z0 = int(((wz / config.WorldScaleX) / map->h) * meshResolution) * ScalingZ; // (map->h / meshResolution)) * (map->h / meshResolution)) * ScalingZ;
	float x1 = x0 + ScalingX;
	float z1 = z0 + ScalingZ;

	if (x1 >= map->w * config.WorldScaleX) x1 = x0;
	if (z1 >= map->h * config.WorldScaleX) z1 = z0;

	float tL = GetHeightFromMap(x0, z0, map);
	float tR = GetHeightFromMap(x1, z0, map);
	float bL = GetHeightFromMap(x0, z1, map);
	float bR = GetHeightFromMap(x1, z1, map);

	float tx = (wx - x0) / ScalingX;
	float tz = (wz - z0) / ScalingZ;

	float L = tL * (1 - tz) + bL * tz;
	float R = tR * (1 - tz) + bR * tz;
	return L * (1 - tx) + R * tx;
}

float barryCentric(vec3 p1, vec3 p2, vec3 p3, vec2 pos) {
	float det = (p2.z - p3.z) * (p1.x - p3.x) + (p3.x - p2.x) * (p1.z - p3.z);
	float l1 = ((p2.z - p3.z) * (pos.x - p3.x) + (p3.x - p2.x) * (pos.y - p3.z)) / det;
	float l2 = ((p3.z - p1.z) * (pos.x - p3.x) + (p1.x - p3.x) * (pos.y - p3.z)) / det;
	float l3 = 1.0f - l1 - l2;
	return l1 * p1.y + l2 * p2.y + l3 * p3.y;
}


float GetPreciseHeightFromMap2(float wx, float wz, SDL_Surface* map) {
	int meshResolution = config.WorldResolution;
	float ScalingX = (TerrainHeightMap->w / meshResolution) * config.WorldScaleX,
		ScalingZ = (TerrainHeightMap->h / meshResolution) * config.WorldScaleX,
		ScalingY = config.WorldScaleY;

	float terrainX = wx - 0;
	float terrainZ = wz - 0;
	float gridSize = (map->w * config.WorldScaleX) / (float)(config.WorldResolution - 1);
	int gridX = (int)floorf(terrainX / gridSize);
	int gridZ = (int)floorf(terrainZ / gridSize);


	float xCoord = (int(terrainX) % int(gridSize)) / gridSize;
	float zCoord = (int(terrainZ) % int(gridSize)) / gridSize;

	float h0 = GetHeightFromMap(gridX * ScalingX, gridZ * ScalingZ, map);
	float h1 = GetHeightFromMap((gridX + 1) * ScalingX, gridZ * ScalingZ, map);
	float h2 = GetHeightFromMap(gridX * ScalingX, (gridZ + 1) * ScalingZ, map);
	float h3 = GetHeightFromMap((gridX + 1) * ScalingX, (gridZ + 1) * ScalingZ, map);

	float answer;
	if (xCoord <= (1 - zCoord)) {
		answer = barryCentric(vec3(0, h0, 0), vec3(1, h1, 0), vec3(0, h2, 1), vec2(xCoord, zCoord));
	}
	else {
		answer = barryCentric(vec3(1, h1, 0), vec3(1, h3, 1), vec3(0, h2, 1), vec2(xCoord, zCoord));
	}

	return answer;
}

SDL_Surface* CreateColorMap(SDL_Surface* heightMap) {
	int width = heightMap->w;
	int height = heightMap->h;
	SDL_Surface* colorMap = SDL_CreateRGBSurfaceWithFormat(0, width, height, 32, SDL_PIXELFORMAT_RGBA32);
	uint8_t* pixels = (uint8_t*)colorMap->pixels;
	for (int x = 0; x < width; x++)
	{
		for (int y = 0; y < height; y++)
		{
			int index = (y * width + x);
			ivec3 val(0);
			int h = (int)(GetHeightFromMap(x * config.WorldScaleX, y * config.WorldScaleX, heightMap) / config.WorldScaleY);

			if (h > 200) val = ivec3(255, 255, 255);
			else if (h > 100) val = ivec3(0, 255, 80);
			else if (h > 80) val = ivec3(255, 255, 150);
			else val = ivec3(105, 105, 105);

			pixels[(int)y * heightMap->pitch + (int)x * heightMap->format->BytesPerPixel + 0] = val.x;
			pixels[(int)y * heightMap->pitch + (int)x * heightMap->format->BytesPerPixel + 1] = val.y;
			pixels[(int)y * heightMap->pitch + (int)x * heightMap->format->BytesPerPixel + 2] = val.z;
		}
	}
	if (!colorMap) {
		LogConsole("Color map not created!");
	}
	return colorMap;
}

ivec3 GetColFromMap(float x, float z, SDL_Surface* map) {
	x /= config.WorldScaleX;
	z /= config.WorldScaleX;
	if (x >= 0 && x < map->w && z >= 0 && z < map->h) {
		ivec3 col = { 0,0,0 };
		uint8_t* pixels = (uint8_t*)map->pixels;
		col.x = pixels[(int)z * map->pitch + (int)x * map->format->BytesPerPixel + 0];
		col.y = pixels[(int)z * map->pitch + (int)x * map->format->BytesPerPixel + 1];
		col.z = pixels[(int)z * map->pitch + (int)x * map->format->BytesPerPixel + 2];
		return col;
	}
	return { 255, 0, 0 };
}

SDL_Surface* CreateNormalMap(SDL_Surface* heightMap) {
	int width = heightMap->w;
	int height = heightMap->h;
	SDL_Surface* normalMap = SDL_CreateRGBSurfaceWithFormat(0, width, height, 32, SDL_PIXELFORMAT_RGBA32);
	uint8_t* pixels = (uint8_t*)normalMap->pixels;

	for (int y = 0; y < height; ++y) {
		for (int x = 0; x < width; ++x) {
			int xLeft = std::max(0, x - 1);
			int xRight = std::min(width - 1, x + 1);
			int yUp = std::max(0, y - 1);
			int yDown = std::min(height - 1, y + 1);

			float heightL = GetHeightFromMap(xLeft * config.WorldScaleX, y * config.WorldScaleX, heightMap) / config.WorldScaleY;
			float heightR = GetHeightFromMap(xRight * config.WorldScaleX, y * config.WorldScaleX, heightMap) / config.WorldScaleY;
			float heightU = GetHeightFromMap(x * config.WorldScaleX, yUp * config.WorldScaleX, heightMap) / config.WorldScaleY;
			float heightD = GetHeightFromMap(x * config.WorldScaleX, yDown * config.WorldScaleX, heightMap) / config.WorldScaleY;

			vec3 normal((heightL - heightR) / config.WorldScaleX, 2.0f / config.WorldScaleY, (heightD - heightU) / config.WorldScaleX);

			normal = glm::normalize(normal);

			Uint8 r = (Uint8)(255.0f * (normal.x * 0.5f + 0.5f));
			Uint8 g = (Uint8)(255.0f * (normal.y * 0.5f + 0.5f));
			Uint8 b = (Uint8)(255.0f * (normal.z * 0.5f + 0.5f));

			pixels[(int)y * heightMap->pitch + (int)x * heightMap->format->BytesPerPixel + 0] = r;
			pixels[(int)y * heightMap->pitch + (int)x * heightMap->format->BytesPerPixel + 1] = g;
			pixels[(int)y * heightMap->pitch + (int)x * heightMap->format->BytesPerPixel + 2] = b;
		}
	}
	if (!heightMap) {
		LogConsole("Normal map not created!");
	}
	return normalMap;
}