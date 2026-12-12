#pragma once

struct Config {
	bool Vsync = 0;
	bool Fullscreen = 0;
	bool DisplayFPSOnConsole = 1;
	bool HideMouse = 1;
	bool enableGrass = 1;
	bool frustumCulling = 0;
	int MaxFps = 9999;
	int windowWidth = 1280;
	int windowHeight = 720;

	int WorldResolution = 900;
	int WorldSize = 2048;
	float WorldScaleX = 10;
	float WorldScaleY = 2;
	int MaxVegetation = 100000;
	int ChunkDivX = 320;
	int ChunkDivY = 320;
	int RenderChunks = 10;
	float viewDist = 2000;

	bool MotionTypeFlying = 1;
};

Config config;
