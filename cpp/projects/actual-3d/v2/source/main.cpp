#pragma region INCLUDES
bool GameRunning = true;
//Definations
#define GLEW_STATIC
//Includes
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <GL/glew.h>
#include <glm/glm.hpp>
#include <iostream>
#include <thread>
#include <vector>
#include <string>
#include <sstream>
//Headers
#include "GameCore/Macros.hpp"
#include "GameCore/Config.hpp"
#include "GameCore/WindowGL.hpp"
#include "GameCore/Utility.hpp"
#include "GameCore/Input.hpp"
#include "GameCore/Shader.hpp"
#include "GameCore/Transformation.hpp"
#include "GameCore/MeshAdvance.hpp"
#include "GameCore/Camera.hpp"
#include "GameCore/Network.hpp"
#include "GameCore/TextureManager.hpp"
#include "GameSpec/PerlinNoise.hpp"
#include "GameSpec/Ray.hpp"
#include "GameSpec/Entity.hpp"
#include "GameSpec/Terrain.hpp"
#include "GameSpec/Chunk.hpp"
//#undef main
using namespace std;
#pragma endregion

#pragma region VARIABLES
//Global
Window *GameWindow;
shared_ptr<Shader> MasterShader;
shared_ptr<Shader> UiShader;
shared_ptr<Shader> ShadowShader;

SDL_Surface* UiCanvas;

Camera camera;
Mesh WaterMesh;
MeshUI UiMesh;
Ray damageRay;
float deltaTime, delta;
#pragma endregion

#pragma region FUNCTIONS
void UpdateChunk(Chunk* ChunkSelected) {
	//Chunk* ChunkSelected = &chunk[currChunk.x][currChunk.y][currChunk.z];
	/*for (int i = 0; i < ChunkSelected->trees.size(); ++i) {
		if (Trees[ChunkSelected->trees[i]].InRange(damageRay)) {
			Trees.mesh.instanceHide[ChunkSelected->Trees[i].id] = 1.0f;//destroy
		}
	}*/
}

void SelectMesh(int id) {
	MasterShader->SetUniform("MeshSelected", id);
	ShadowShader->SetUniform("MeshSelected", id);
}

void UpdateSwitch(float& Switch) {
	const float bias = 0.1f;
	if (Switch < 0.0f) {
		Switch += deltaTime;
	}
	if (Switch > 0.0f && Switch < bias) {
		Switch = 0.0f;
	}
}


void Update() {
	//Variables
	static SDL_Event event;
	static bool mouse_hide = config.HideMouse;
	static bool flight = config.MotionTypeFlying;
	static Uint32 frameTick = 0, lastFrameTick = 0, updateTick = 0, lastUpdateTick = 0;
	static Camera shadowCamera(Transformation(vec3(1024 / 2, 1024/2, 1024 / 2)), glm::ortho(-35.0f*2, 35.0f*2, -35.0f*2, 35.0f*2, 0.1f, 1000.0f));
	static vec3 camDir(3.1414f, 0.0f, 0.0f), oldCamDir, camMove;
	static vec3 sunPos = vec3(0);
	static vec3 sunDir = vec3(0);
	static float inAir = 0.0f;
	static float camRotYOffset = 0.0f;
	static float camRotZOffset = 0.0f;
	static float flipSwitch = 0.0f;
	static int playerCrouch = 0;
	static float panning = 0.0f; 
	static float degreeToRadian = 1.0f / 57.2957795f;
	static float time = 0.8f;
	static float animtime = 0.0f;

	//Get delta
	frameTick = SDL_GetTicks64();
	deltaTime = (frameTick - lastFrameTick) / 1000.0f;
	delta = 16.666f / (frameTick - lastFrameTick);
	lastFrameTick = frameTick;

	//Events
	while (SDL_PollEvent(&event)) {
		if (event.type == SDL_QUIT) {
			GameRunning = false;
		}
	}

	GetInput();
	if (keyboard[SDL_SCANCODE_ESCAPE]) { GameRunning = false; }


	//Mouse delta
	int dx = 0, dy = 0;
	SDL_GetRelativeMouseState(&dx, &dy);
	if (!mouse_hide) {
		dx = 0;
		dy = 0;
	}

	//Camera Rotation
	camDir.x += (dx)*deltaTime * delta;
	camDir.y -= (dy)*deltaTime * delta;
	if (isnan(camDir.x) || isnan(camDir.y)) {
		camDir = oldCamDir;
	}
	else {
		camDir.y = glm::clamp(camDir.y, -3.1415f * .5f, 3.1415f * .5f);
		camera.m_Transformation.Rotation = glm::angleAxis(camDir.x, vec3(0, -1, 0)) * glm::angleAxis(camDir.y + camRotYOffset, vec3(1, 0, 0)) * glm::angleAxis(camDir.z + panning + camRotZOffset, vec3(0, 0, -1));
	}
	oldCamDir = camDir;

	//Camera Movement Vector
	glm::mat3 camRot = glm::toMat3(glm::conjugate(camera.m_Transformation.Rotation));
	static bool shiftKey = 0;
	if(!inAir) shiftKey = keyboard[SDL_SCANCODE_LSHIFT];
	playerCrouch = keyboard[SDL_SCANCODE_C];
	float speed = 4 * (5 + 15 * shiftKey);
	if (playerCrouch == 1) speed *= 0.35;
	vec3 camMoveVector = (vec3((keyboard[SDL_SCANCODE_D] - keyboard[SDL_SCANCODE_A]), 0, (keyboard[SDL_SCANCODE_S] - keyboard[SDL_SCANCODE_W])) * camRot);
	camMoveVector.y = 0;
	camMoveVector = Normalize(camMoveVector);
	camMoveVector *= speed * deltaTime;
	camMove += (camMoveVector - camMove) * 5.0f * deltaTime;
	camMove = camMoveVector;

	float gravity = 10.0f;
	camMove.y -= gravity * deltaTime;
	if (keyboard[SDL_SCANCODE_SPACE] && inAir == 0.0f) {
		camMove.y = 3.0f + 0.01f * (speed);
		inAir = 1.0f;
	}
	
	panning += (keyboard[SDL_SCANCODE_D] - keyboard[SDL_SCANCODE_A]) * deltaTime; 
	if ((keyboard[SDL_SCANCODE_D] - keyboard[SDL_SCANCODE_A]) == 0) {
  		panning *= 0.8f;
	}
	panning = glm::fclamp(panning, -0.2f, 0.2f);

	int flipKey = SDL_SCANCODE_V;
	if (flipSwitch == 0.0f && !keyboard[flipKey]) {
		flipSwitch = 1.0f;
	}
	if (flipSwitch == 1.0f && keyboard[flipKey]) {
		if (keyboard[SDL_SCANCODE_A] - keyboard[SDL_SCANCODE_D])
		camRotZOffset = 3.1415f * 2.0f * (keyboard[SDL_SCANCODE_A] - keyboard[SDL_SCANCODE_D]);
		else
		camRotYOffset = 3.1415f * 2.0f * (keyboard[SDL_SCANCODE_W] - keyboard[SDL_SCANCODE_S]);
		flipSwitch = -0.5f;
	}
	UpdateSwitch(flipSwitch);

	if (camRotZOffset * camRotYOffset != 0 && inAir == 0.0f) playerCrouch = 2;

	static float camRotYHelper;
	static float camRotYAccel = 15.0f;
	if (camRotYOffset > 0.0f) {
		camRotYOffset -= deltaTime * camRotYAccel;
		camRotYAccel-= deltaTime * 10;
	}
	else if (camRotYOffset < 0.0f) {
		camRotYOffset += deltaTime * camRotYAccel;
		camRotYAccel-= deltaTime * 10;
	}

	if (camRotYHelper * camRotYOffset < 0.0f) {
		camRotYOffset = 0;
		camRotYAccel = 15.0f;
	}
	camRotYHelper = camRotYOffset;
	
	static float camRotZHelper;
	static float camRotZAccel = 15.0f;
	if (camRotZOffset > 0.0f) {
		camRotZOffset -= deltaTime * camRotZAccel;
		camRotZAccel -= deltaTime * 10;
	}
	else if (camRotZOffset < 0.0f) {
		camRotZOffset += deltaTime * camRotZAccel;
		camRotZAccel -= deltaTime * 10;
	}

	if (camRotZHelper * camRotZOffset < 0.0f) {
		camRotZOffset = 0;
		camRotZAccel = 15.0f;
	}
	camRotZHelper = camRotZOffset;

	camera.m_Transformation.Position += camMove;

	vec3 camLook = (vec3(0, 0, -1) * camRot);
	damageRay = Ray(camera.m_Transformation.Position, camLook, 1000.0f);
	ivec3 camChunk = GetChunkIndexFromPos(camera.m_Transformation.Position);
	//UpdateChunks(camChunk, 2);
	//Trees.mesh.Update();


	float height = GetHeightAtPos(camera.m_Transformation.Position.x, camera.m_Transformation.Position.z);
	if (camera.m_Transformation.Position.y < height + 3 + 2 * (1 -playerCrouch)) {
		camera.m_Transformation.Position.y = height + 3 + 2 *(1- playerCrouch);
		camMove.y = 0;
		inAir = 0.0f;
	}

	if (keyboard[SDL_SCANCODE_LCTRL])
	{
		updateTick = SDL_GetTicks();
		float tickDiff = updateTick - lastUpdateTick;
		if (tickDiff >= 200) {
			lastUpdateTick = updateTick;
			if (!mouse_hide) {
				SDL_SetRelativeMouseMode(SDL_TRUE);
				mouse_hide = true;
			}
			else {
				SDL_WarpMouseInWindow(GameWindow->Display, GameWindow->Width / 2, GameWindow->Height / 2);
				SDL_SetRelativeMouseMode(SDL_FALSE);
				mouse_hide = false;
			}
		}
	}

	//Shader Updates
	time += deltaTime * 0.01f;
	//if ((sin(time) + 1) * 0.5f < 0.6f) time += 0.4f;
	animtime += deltaTime;
	
	sunDir = glm::normalize(vec3(sinf(time) * 0.1, sinf(time), cosf(time)));
	sunPos = (-sunDir * (float)2048 + (float)2048 / 2);

	MasterShader->SetUniform("time", time);
	MasterShader->SetUniform("animtime", animtime);
	MasterShader->SetUniform("cam", camera.m_Transformation.Position);
	MasterShader->SetUniform("sunDir", sunDir);
	MasterShader->SetUniform("u_WVP", camera.GetViewProjection());
	MasterShader->SetUniform("viewDist", config.viewDist);

	ShadowShader->Bind();
	shadowCamera.m_Transformation.Position = sunPos;
	shadowCamera.m_Transformation.Rotation = glm::quatLookAt(sunDir, vec3(0, 1, 0));
	vec3 lightPos = vec3(0);
	lightPos.y = GetHeightAtPos(lightPos.x, lightPos.z) + 100.0f;
	mat4 orthogonalProjection = glm::ortho(-35.0f, 35.0f, -35.0f, 35.0f, 0.1f, 175.0f);
	mat4 lightView = glm::lookAt(lightPos, lightPos + vec3(1, -1 ,1), vec3(0.0f, 1.0f, 0.0f));
	mat4 lightProjection = orthogonalProjection * lightView;//shadowCamera.GetViewProjection();
	ShadowShader->SetUniform("lightProjection", lightProjection);
	MasterShader->Bind();
	MasterShader->SetUniform("lightProjection", lightProjection);

	vec3 skyCol = vec3(0.6f, 0.8f, 1.0f) * (sin(time) + 1) * 0.5f;
	MasterShader->SetUniform("fogCol", skyCol);
	glClearColor(skyCol.x, skyCol.y, skyCol.z, 1.0f);

	//GenerateNewChunks();
}

#pragma endregion

int main(int argc, char** argv) {
#pragma region Init

#pragma region GameInit
	if (SDL_Init(SDL_INIT_EVERYTHING) != 0)
	{ 
		LogConsole("SDL_Init Error: " + string(SDL_GetError()));
		return -1; 
	}
	if (!(IMG_Init(IMG_INIT_PNG) & IMG_INIT_PNG)) {
		LogConsole("IMG_Init Error: " + string(IMG_GetError()));
		SDL_Quit();
		return -1;
	}

	GameWindow = new Window( config.windowWidth, config.windowHeight, "Actual 3D", config.Fullscreen, config.Vsync);
	
	glCullFace(GL_BACK);
	glFrontFace(GL_CW);

	FPSCounter fpsCounter;
	fpsCounter.DisplayFPSOnConsole = config.DisplayFPSOnConsole;

	camera = Camera(Transformation(vec3(2048 * config.WorldScaleX / 2, 0, 2048 * config.WorldScaleX / 2)),	//Position
		glm::perspective(glm::radians(70.0f),																//Projection
			GameWindow->Width / float(GameWindow->Height),													//Aspect Ratio
			0.4f, config.viewDist));																					//ZClipping


	MasterShader = Shader::Load("game.vert", "game.frag");
	MasterShader->Bind();

	if (0) {
		GlLoadImg("terrainFav.jpg", 1, MasterShader->m_programID);
		GlLoadImg("treeFav.png", 1, MasterShader->m_programID);
		GlLoadImg("grassFav.png", 1, MasterShader->m_programID);
		GlLoadImg("C2.png", 0, MasterShader->m_programID);
	}
	else {
		GlLoadImg("terrainNew.png", 1, MasterShader->m_programID);
		GlLoadImg("treeNew.png", 1, MasterShader->m_programID);
		GlLoadImg("grassNew.png", 1, MasterShader->m_programID);
		GlLoadImg("C2.png", 0, MasterShader->m_programID);
	}

	UiShader = Shader::Load("ui.vert", "ui.frag");
	UiShader->Bind();
	UiCanvas = SDL_CreateRGBSurfaceWithFormat(0, GameWindow->Width, GameWindow->Height, 32, SDL_PIXELFORMAT_RGBA32);
	glUniform1i(glGetUniformLocation(UiShader->m_programID, "u_texture0"), 0);

	SDL_Rect r({ 10, 10, 400, 40 });
	SDL_FillRect(UiCanvas, &r, SDL_MapRGB(UiCanvas->format, 255, 0, 0));
	GLuint uiTextureId = GlSurfImgCustom(UiCanvas, 0, UiShader->m_programID, 15);

	UiMesh.vertices.push_back({ vec3(-1, -1, 1.0), vec2(0,0)}); //Screen View
	UiMesh.vertices.push_back({ vec3(1, -1, 1.0), vec2(1,0)});
	UiMesh.vertices.push_back({ vec3(1, 1, 1.0), vec2(1,1)});
	UiMesh.vertices.push_back({ vec3(-1, -1, 1.0), vec2(0,0)});
	UiMesh.vertices.push_back({ vec3(-1, 1, 1.0), vec2(0,1)});
	UiMesh.vertices.push_back({ vec3(1, 1, 1.0), vec2(1,1)});
	/*UiMesh.vertices.push_back({vec3(-0.9, -0.9, 1.0), vec2(0,0)}); //Map View
	UiMesh.vertices.push_back({ vec3(-0.4, -0.9, 1.0), vec2(1,0)});
	UiMesh.vertices.push_back({ vec3(-0.4, 0, 1.0), vec2(1,1)});
	UiMesh.vertices.push_back({ vec3(-0.9, -0.9, 1.0), vec2(0,0)});
	UiMesh.vertices.push_back({ vec3(-0.9, 0, 1.0), vec2(0,1)});
	UiMesh.vertices.push_back({ vec3(-0.4, 0, 1.0), vec2(1,1)});*/
	UiMesh.CreateMesh();

#pragma region ShadowMap
	ShadowShader = Shader::Load("shadowMap.vert", "shadowMap.frag");
	ShadowShader->Bind();
	glUniform1i(glGetUniformLocation(ShadowShader->m_programID, "u_texture1"), 1);
	unsigned int shadowMap;
	unsigned int shadowMapWidth = 1280, shadowMapHeight = 1280;
	const int offset = 33984;
	glActiveTexture(offset + 14);
	glGenTextures(1, &shadowMap);
	glBindTexture(GL_TEXTURE_2D, shadowMap);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT, shadowMapWidth, shadowMapHeight, 0, GL_DEPTH_COMPONENT, GL_FLOAT, NULL);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
	float clampColor[] = { 1.0f, 1.0f, 1.0f, 1.0f };
	glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, clampColor);
	glUniform1i(glGetUniformLocation(UiShader->m_programID, "u_texture14"), 14);
	glUniform1i(glGetUniformLocation(MasterShader->m_programID, "u_texture14"), 14);

	unsigned int shadowMapFBO;
	glGenFramebuffers(1, &shadowMapFBO);
	glBindFramebuffer(GL_FRAMEBUFFER, shadowMapFBO);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, shadowMap, 0);
	glDrawBuffer(GL_NONE);
	glReadBuffer(GL_NONE);
#pragma endregion

#pragma region WaterMap 
	GLuint fbo;
	glGenFramebuffers(1, &fbo);
	glBindFramebuffer(GL_FRAMEBUFFER, fbo);

	GLuint reflectionTexture;
	glActiveTexture(offset + 13);
	glGenTextures(1, &reflectionTexture);
	glBindTexture(GL_TEXTURE_2D, reflectionTexture);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, 1280, 1280, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, reflectionTexture, 0);

	GLuint depthBuffer;
	glGenRenderbuffers(1, &depthBuffer);
	glBindRenderbuffer(GL_RENDERBUFFER, depthBuffer);
	glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT, 1280, 1280);
	glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, depthBuffer);

	if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
		std::cerr << "Framebuffer is not complete!" << std::endl;
		return -1;
	}

	/*glBindFramebuffer(GL_FRAMEBUFFER, fbo);
	glViewport(0, 0, 1280, 1280);
	// Render your scene here
	glBindFramebuffer(GL_FRAMEBUFFER, 0);

	glBindTexture(GL_TEXTURE_2D, reflectionTexture);
	// Use the texture in your shader*/

#pragma endregion
	
	CreateChunkSystem(vec3(2048 * config.WorldScaleX, 256 * config.WorldScaleY, 2048 * config.WorldScaleX), vec3(config.ChunkDivX, 1, config.ChunkDivY));
	if (config.HideMouse) {
		SDL_SetRelativeMouseMode(SDL_TRUE);
	}

#pragma endregion

#pragma region WorldInit
	LandMesh.CreateMesh(TerrainId);

	int meshResolution = config.WorldResolution;
	float ScalingX = (2048 / meshResolution) * config.WorldScaleX,
		ScalingZ = (2048 / meshResolution) * config.WorldScaleX,
		ScalingY = config.WorldScaleY;
	vec3 worldPos = vec3(0);


	meshResolution = 100;
	ScalingX = (2048 / meshResolution) * config.WorldScaleX,
	ScalingZ = (2048 / meshResolution) * config.WorldScaleX,
	ScalingY = config.WorldScaleY;
	//WaterPlane
	{
		WaterMesh.vertices.reserve(meshResolution * meshResolution);
		for (float z = 0; z < meshResolution; ++z)
			for (float x = 0; x < meshResolution; ++x) {
				worldPos.x = x * ScalingX;
				worldPos.z = z * ScalingZ;
				worldPos.y = 95 * ScalingY;
				WaterMesh.vertices.push_back({ vec3(worldPos.x, worldPos.y, worldPos.z),		//Position
					vec2( worldPos.x / 2048, worldPos.z / 2048 ),								//Texture Coords
					vec3(0, 1, 0) });															//Normal
			}

		GLuint a, b, c, d;
		WaterMesh.indices.reserve((meshResolution - 1) * (meshResolution - 1) * 6);
		for (int z = 0; z < meshResolution - 1; ++z)
			for (int x = 0; x < meshResolution - 1; ++x)
			{
				a = z * meshResolution + x;
				b = z * meshResolution + x + 1;
				c = (z + 1) * meshResolution + x + 1;
				d = (z + 1) * meshResolution + x;
				WaterMesh.indices.insert(WaterMesh.indices.end(), { a,b,c,a,c,d });
			}
		WaterMesh.CreateMesh(WaterId);
		LogConsole("Water Mesh created");
	}

	//Trees
	worldPos = vec3(0);
	ScalingX = 1;
	ScalingY = 1;
	{
		int LOD = 0;
		Trees.mesh.push_back({});
		float px = worldPos.x, pz = worldPos.y, py = worldPos.y, vr = 15, hr = 40;
		Trees.mesh[LOD].vertices.push_back({vec3((px - vr) * ScalingX , (py)*ScalingY        , pz * ScalingX) , vec2(1, 1) , vec3(0, 1, 0)});
		Trees.mesh[LOD].vertices.push_back({ vec3((px - vr) * ScalingX , (py + hr) * ScalingY , pz * ScalingX) , vec2(1, 0) , vec3(0, 1, 0) });
		Trees.mesh[LOD].vertices.push_back({ vec3((px + vr) * ScalingX , (py + hr) * ScalingY , pz * ScalingX) , vec2(0, 0) , vec3(0, 1, 0) });
		Trees.mesh[LOD].vertices.push_back({ vec3((px + vr) * ScalingX , (py)*ScalingY        , pz * ScalingX) , vec2(0, 1) , vec3(0, 1, 0) });

		Trees.mesh[LOD].vertices.push_back({ vec3((px)*ScalingX , (py)*ScalingY      , (pz - vr) * ScalingX) , vec2(1, 1) , vec3(0, 1, 0) });
		Trees.mesh[LOD].vertices.push_back({ vec3((px)*ScalingX , (py+hr) * ScalingY , (pz - vr) * ScalingX) , vec2(1, 0) , vec3(0, 1, 0) });
		Trees.mesh[LOD].vertices.push_back({ vec3((px)*ScalingX , (py+hr) * ScalingY , (pz + vr) * ScalingX) , vec2(0, 0) , vec3(0, 1, 0) });
		Trees.mesh[LOD].vertices.push_back({ vec3((px)*ScalingX , (py)*ScalingY      , (pz + vr) * ScalingX) , vec2(0, 1) , vec3(0, 1, 0) });
	
		GLuint l = 0;
		Trees.mesh[LOD].indices.insert(Trees.mesh[LOD].indices.end(), { l,l + 1,l + 2,l,l + 2,l + 3 });
		Trees.mesh[LOD].indices.insert(Trees.mesh[LOD].indices.end(), { l + 4,l + 5,l + 6,l + 4,l + 6,l + 7 });
		Trees.mesh[LOD].CreateMesh(TreeId);
	}

	//Grass
	worldPos = vec3(0);
	ScalingX = 1;
	ScalingY = 1;
	{
		int LOD = 0;
		Grass.mesh.push_back({});
		float px = worldPos.x, pz = worldPos.y, py = worldPos.y, vr = 4, hr = 4;
		Grass.mesh[LOD].vertices.push_back({ vec3((px - vr) * ScalingX , (py)*ScalingY        , pz * ScalingX) , vec2(1, 1) , vec3(0, 1, 0) });
		Grass.mesh[LOD].vertices.push_back({ vec3((px - vr) * ScalingX , (py + hr) * ScalingY , pz * ScalingX) , vec2(1, 0) , vec3(0, 1, 0) });
		Grass.mesh[LOD].vertices.push_back({ vec3((px + vr) * ScalingX , (py + hr) * ScalingY , pz * ScalingX) , vec2(0, 0) , vec3(0, 1, 0) });
		Grass.mesh[LOD].vertices.push_back({ vec3((px + vr) * ScalingX , (py)*ScalingY        , pz * ScalingX) , vec2(0, 1) , vec3(0, 1, 0) });

		Grass.mesh[LOD].vertices.push_back({ vec3((px)*ScalingX , (py)*ScalingY        , (pz - vr) * ScalingX) , vec2(1, 1) , vec3(0, 1, 0) });
		Grass.mesh[LOD].vertices.push_back({ vec3((px)*ScalingX , (py + hr) * ScalingY , (pz - vr) * ScalingX) , vec2(1, 0) , vec3(0, 1, 0) });
		Grass.mesh[LOD].vertices.push_back({ vec3((px)*ScalingX , (py + hr) * ScalingY , (pz + vr) * ScalingX) , vec2(0, 0) , vec3(0, 1, 0) });
		Grass.mesh[LOD].vertices.push_back({ vec3((px)*ScalingX , (py)*ScalingY        , (pz + vr) * ScalingX) , vec2(0, 1) , vec3(0, 1, 0) });

		GLuint l = 0;
		Grass.mesh[LOD].indices.insert(Grass.mesh[LOD].indices.end(), { l,l + 1,l + 2,l,l + 2,l + 3 });
		Grass.mesh[LOD].indices.insert(Grass.mesh[LOD].indices.end(), { l + 4,l + 5,l + 6,l + 4,l + 6,l + 7 });
		Grass.mesh[LOD].CreateMesh(GrassId);
	}
#pragma endregion

#pragma endregion

	ChunkGenThread = thread(StartChunkGenThread);
	LogConsole(" ");
	LogConsole("Starting Game");

	while (GameRunning) {
		Uint32 frameStart = SDL_GetTicks();
		static Uint32 frameDelay = Uint32(1000.0f / config.MaxFps);

		Update();

		frustum = extractFrustum(camera.GetViewProjection());

		//Load Chunks
		ivec3 currentPlayerCp = GetChunkIndexFromPos(camera.m_Transformation.Position);
		static ivec3 PlayerCp(-9999);
		if (PlayerCp != currentPlayerCp) {
			Trees.Unlock();
			Grass.Unlock();
			LandMesh.Unlock();
			RenderChunks(currentPlayerCp, config.RenderChunks);

			Trees.Lock();
			Grass.Lock();
			LandMesh.Lock();
			PlayerCp = currentPlayerCp;
		}

		GenerateWaitingChunks();

		//Shadow Map
		/*glViewport(0, 0, shadowMapWidth, shadowMapHeight);
		glBindFramebuffer(GL_FRAMEBUFFER, shadowMapFBO);
		glClear(GL_DEPTH_BUFFER_BIT);
		ShadowShader->Bind();
		//glCullFace(GL_FRONT);
		glEnable(GL_DEPTH_TEST);
		glEnable(GL_CULL_FACE);
		//LandMesh.Draw();
		glDisable(GL_CULL_FACE); //Trees.mesh & Grass.mesh usese billboarding
		Trees.mesh.Draw();*/

		//Game Render
		glViewport(0, 0, GameWindow->Width, GameWindow->Height);
		glBindFramebuffer(GL_FRAMEBUFFER, 0);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
		MasterShader->Bind();
		glEnable(GL_DEPTH_TEST);
		glEnable(GL_CULL_FACE);
		//WaterMesh.Draw();
		LandMesh.Draw();
		glDisable(GL_CULL_FACE); //Trees.mesh & Grass.mesh usese billboarding
		Trees.Render();
		Grass.Render();

		//Ui Render
		SDL_FillRect(UiCanvas, NULL, SDL_MapRGBA(UiCanvas->format, 0, 0, 0, 0));
		SDL_Rect r0({ 70, 5, 140, 40 });
		SDL_Rect r({ 10, 5, 60, 40 });
		SDL_Rect r2({ 10, 10, fpsCounter.fps, 30 });
		SDL_FillRect(UiCanvas, &r0, SDL_MapRGBA(UiCanvas->format, 0, 0, 0, 255));
		SDL_FillRect(UiCanvas, &r, SDL_MapRGBA(UiCanvas->format, 150, 0, 0, 255));
		SDL_FillRect(UiCanvas, &r2, SDL_MapRGBA(UiCanvas->format, 255, 0, 0, 255));
		glBindTexture(GL_TEXTURE_2D, uiTextureId);
		GLint internalFormat = (UiCanvas->format->BytesPerPixel == 4) ? GL_RGBA : GL_RGB;
		GLenum format = (UiCanvas->format->BytesPerPixel == 4) ? GL_RGBA : GL_RGB;
		glTexImage2D(GL_TEXTURE_2D, 0, internalFormat, UiCanvas->w, UiCanvas->h, 0, format, GL_UNSIGNED_BYTE, UiCanvas->pixels);
		glDisable(GL_CULL_FACE);
		glDisable(GL_DEPTH_TEST);
		UiShader->Bind();
		UiMesh.Draw();

		//Finish Render
		MasterShader->Bind();
		GameWindow->Output();
		fpsCounter.update();

		Uint32 frameTime = SDL_GetTicks() - frameStart;
		if (frameDelay > frameTime) {
			SDL_Delay(frameDelay - frameTime);
		}
	}

	ChunkGenThread.join();

	SDL_SetRelativeMouseMode(SDL_FALSE);
	SDL_Quit();
	return 0;

}