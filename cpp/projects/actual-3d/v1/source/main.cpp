#pragma region Includes
#define GLEW_STATIC
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <GL/glew.h>
#include <glm/glm.hpp>
#include <iostream>
#include <thread>
#include <vector>
#include <string>
#include <sstream>
#include <chrono>

#define vec2 glm::vec2
#define ivec3 glm::ivec3
#define vec3 glm::vec3

#include "Config.hpp"
#include "WindowGL.hpp"
#include "Utility.hpp"
#include "Input.hpp"
#include "Shader.hpp"
#include "Transformation.hpp"
#include "MeshAdvance.hpp"
//#include "Chunk.hpp"
#include "PerlinNoise.hpp"
#include "Camera.hpp"
#include "Network.hpp"
#undef main
using namespace std;
#pragma endregion

#pragma region GlobalVariables
//GLOBAL VARIABLES---------------------------------------------------------------//
bool program_exit;

Window *window;
shared_ptr<Shader> shader;
shared_ptr<Shader> shadowShader;

SDL_Surface* HeightSurface;
SDL_Surface* ColorSurface;
SDL_Surface* NormalSurface;

Config config;

Mesh landscape;
MeshInstanced trees;
MeshInstanced grass;
vec3 lightPos = vec3(100, 100, 100);
#pragma endregion

#pragma region Functions
//FUNCTIONS-----------------------------------------------------------------------------//
void Update();

void SelectResource(int id) {
	shader->SetUniform("SelectedResource", id);
}

SDL_Surface* CreateHeightMap(vec2 offset) {
	SDL_Surface* heightMap = IMG_Load("resource/images/D2.png");
	uint8_t* pixels = (uint8_t*)heightMap->pixels;
	int windowWidth = 1024;
	int windowHeight = 1024;
	const int GRID_SIZE = 256;
	for (int x = 0; x < windowWidth; x++)
	{
		for (int y = 0; y < windowHeight; y++)
		{
			int index = (y * windowWidth + x);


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

			//heightMap[index] = val;
			pixels[(int)y * heightMap->pitch + (int)x * heightMap->format->BytesPerPixel + 0] = val *255;
		}
	}
	return heightMap;
}

uint8_t GetHeight(float x, float z) {
	if (x >= 0 && x < 1024 && z >= 0 && z < 1024) {
		static uint8_t* pixels = (uint8_t*)HeightSurface->pixels;
		return pixels[(int)z * HeightSurface->pitch + (int)x * HeightSurface->format->BytesPerPixel + 0];
	}
}

vec3 GetNormal(float x, float z) {
	vec3 normal = { 0,0,0 };
	if (x >= 0 && x < 1024 && z >= 0 && z < 1024) {
		static uint8_t* pixels = (uint8_t*)NormalSurface->pixels;
		normal.x = pixels[(int)z * NormalSurface->pitch + (int)x * NormalSurface->format->BytesPerPixel + 0];
		normal.y = pixels[(int)z * NormalSurface->pitch + (int)x * NormalSurface->format->BytesPerPixel + 1];
		normal.z = pixels[(int)z * NormalSurface->pitch + (int)x * NormalSurface->format->BytesPerPixel + 2];
		return normal;
	}
	return { 0, 1, 0 };
}

vec3 GetCol(float x, float z) {
	vec3 normal = { 0,0,0 };
	if (x >= 0 && x < 1024 && z >= 0 && z < 1024) {
		static uint8_t* pixels = (uint8_t*)ColorSurface->pixels;
		normal.x = pixels[(int)z * ColorSurface->pitch + (int)x * ColorSurface->format->BytesPerPixel + 0];
		normal.y = pixels[(int)z * ColorSurface->pitch + (int)x * ColorSurface->format->BytesPerPixel + 1];
		normal.z = pixels[(int)z * ColorSurface->pitch + (int)x * ColorSurface->format->BytesPerPixel + 2];
		return normal;
	}
	return { 0, 1, 0 };
}

GLuint GlLoadImg(string name, bool mipmap) {
	const int offset = 33984;
	static int i = -1;
	++i;
	glActiveTexture(offset + i);
	GLuint textureID;
	string path = "./resource/images/" + name;
	SDL_Surface* imgSurface = IMG_Load(path.c_str());
	if (imgSurface == nullptr) {
		return -1;
	}
	glGenTextures(1, &textureID);
	glBindTexture(GL_TEXTURE_2D, textureID);
	GLint internalFormat = (imgSurface->format->BytesPerPixel == 4) ? GL_RGBA : GL_RGB;
	GLenum format = (imgSurface->format->BytesPerPixel == 4) ? GL_RGBA : GL_RGB;
	glTexImage2D(GL_TEXTURE_2D, 0, internalFormat, imgSurface->w, imgSurface->h, 0, format, GL_UNSIGNED_BYTE, imgSurface->pixels);
	if (mipmap) {
		glGenerateMipmap(GL_TEXTURE_2D);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST_MIPMAP_NEAREST);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	}
	else {
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	}
	SDL_FreeSurface(imgSurface);
	string textureUniform = "u_texture" + to_string(i);
	glUniform1i(glGetUniformLocation(shader->m_programID, textureUniform.c_str()), i);
	return textureID;
}

string VecToStr(vec3 myVec) {
	ostringstream oss;
	oss << "(" << myVec.x << ", " << myVec.y << ", " << myVec.z << ")";
	return oss.str();
}

string VecToStr(ivec3 myVec) {
	ostringstream oss;
	oss << "(" << myVec.x << ", " << myVec.y << ", " << myVec.z << ")";
	return oss.str();
}
#pragma endregion

int main(int argc, char** argv) {

#pragma region Init
	//--------------Initialize---------------------//
	if (SDL_Init(SDL_INIT_EVERYTHING) != 0)
	{ 
		std::cout << "SDL_Init Error: " << SDL_GetError() << std::endl; 
		return 1; 
	}
	if (!(IMG_Init(IMG_INIT_PNG) & IMG_INIT_PNG)) {
		std::cout << "IMG_Init Error: " << IMG_GetError() << std::endl;
		SDL_Quit();
		return 1;
	}

	window = new Window(1280, 720, "Actual 3D", config.Fullscreen, config.Vsync);

	FPSCounter fpsCounter;
	fpsCounter.displayFPS = config.DisplayFPS;

	glEnable(GL_DEPTH_TEST);
	glCullFace(GL_BACK);
	glFrontFace(GL_CW);
	glClearColor(0.6f, 0.8f, 1.0f, 1.0f);

	shader = Shader::Load("vertexShader.vert", "fragmentShader.frag");
	shader->Bind();

	HeightSurface = IMG_Load("resource/images/D1.png"); //CreateHeightMap(vec2(0));
	ColorSurface = IMG_Load("resource/images/C1.png");
	NormalSurface = IMG_Load("resource/images/N1.png");
	GlLoadImg("C1.png", 0);
	GlLoadImg("tree3.png", 1);
	GlLoadImg("grass4.png", 0);

	//shadowShader = Shader::Load("shadowMap.vert", "shadowMap.frag");
	//shadowShader->Bind();
	mat4 orthgonalProjection = glm::ortho(-35.0f, 35.0f, -35.0f, 35.0f, 0.1f, 75.0f);
	mat4 lightView = glm::lookAt(20.0f * lightPos, vec3(0.0f, 0.0f, 0.0f), vec3(0.0f, 1.0f, 0.0f));
	mat4 lightProjection = orthgonalProjection * lightView;
	/*shadowShader->SetUniform("lightProjection", lightProjection);

	unsigned int shadowMapFBO;
	glGenFramebuffers(1, &shadowMapFBO);

	unsigned int shadowMapWidth = 2048, shadowMapHeight = 2048;
	unsigned int shadowMap;
	glGenTextures(1, &shadowMap);
	glBindTexture(GL_TEXTURE_2D, shadowMap);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT, shadowMapWidth, shadowMapHeight, 0, GL_DEPTH_COMPONENT, GL_FLOAT, NULL);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
	float clampColor[] = { 1.0f, 1.0f, 1.0f, 1.0f };
	glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, clampColor);

	glBindFramebuffer(GL_FRAMEBUFFER, shadowMapFBO);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, shadowMap, 0);
	glDrawBuffer(GL_NONE);
	glReadBuffer(GL_NONE);
	glBindFramebuffer(GL_FRAMEBUFFER, 0);*/

	//CreateChunkSystem(1024, 20);
	//StartNetwork();

	int row = config.LandscapeRow;
	float scale = 1024.0f / row, vr = config.LandscapeVerticalScale;
	
	//Landscape
	{
		for(float z = 0; z < row; ++z)
			for (float x = 0; x < row; ++x)
				landscape.vertices.push_back({ vec3(x * vr * scale, GetHeight(x * scale, z * scale), vr * z * scale), vec2(float(x* scale)/1024, float(z* scale)/1024) , GetNormal(x* scale, z* scale)});

		GLuint a, b, c, d;
		for (int z = 0; z < row - 1; ++z)
			for (int x = 0; x < row - 1; ++x)
			{
				a = z * row + x;
				b = z * row + x + 1;
				c = (z + 1) * row + x + 1;
				d = (z + 1) * row + x;
				landscape.indices.insert(landscape.indices.end(), {a,b,c,a,c,d});
			}
		landscape.CreateMesh(0);
	}

	scale = 1;
	//Trees
	{
		float px = 0.0f, pz = 0.0f, h = 0.0f, vr = 4*1.5, hr = 15*2;
		trees.vertices.push_back({ vec3((px - vr) * scale, h, pz * scale)            , vec2(1, 1) , GetNormal(px * scale, pz * scale) });
		trees.vertices.push_back({ vec3((px - vr) * scale, h + hr, pz * scale)        , vec2(1, 0) , GetNormal(px * scale, pz * scale) });
		trees.vertices.push_back({ vec3((px + vr) * scale, h + hr, pz * scale), vec2(0, 0) , GetNormal(px * scale, pz * scale) });
		trees.vertices.push_back({ vec3((px + vr) * scale, h, pz * scale)    , vec2(0, 1) , GetNormal(px * scale, pz * scale) });

		trees.vertices.push_back({ vec3((px)*scale, h, (pz - vr) * scale)            , vec2(1, 1) , GetNormal(px * scale, pz * scale) });
		trees.vertices.push_back({ vec3((px)*scale, h + hr, (pz - vr) * scale)        , vec2(1, 0) , GetNormal(px * scale, pz * scale) });
		trees.vertices.push_back({ vec3((px)*scale, h + hr, (pz + vr) * scale), vec2(0, 0) , GetNormal(px * scale, pz * scale) });
		trees.vertices.push_back({ vec3((px)*scale, h, (pz + vr) * scale)    , vec2(0, 1) , GetNormal(px * scale, pz * scale) });
	
		GLuint l = 0;
		trees.indices.insert(trees.indices.end(), { l,l + 1,l + 2,l,l + 2,l + 3 });
		trees.indices.insert(trees.indices.end(), { l + 4,l + 5,l + 6,l + 4,l + 6,l + 7 });
		
		int range = config.vegetation;
		int treeId = 0;
		for (int i = 0; i < range; ++i) {
			float px = Random(0.0f, 1024.0f);
			float pz = Random(0.0f,  1024.0f);
			float py = GetHeight(px, pz);
			vec3 Col = GetCol(px, pz);
			if (Col.g > Col.b) {
				trees.instancePos.push_back(vec3(px * config.LandscapeVerticalScale, py, pz * config.LandscapeVerticalScale));
				treeId++;
				//ivec3 cp = GetChunkFromPos(vec3(px, py, pz));
				//chunk[cp.x][cp.y][cp.z].Trees.push_back(treeId);
				//chunk[cp.x][cp.y][cp.z].Trees.push_back(BoundingVolume(i, px - vr, py, pz - vr, vr * 2, hr, vr * 2));
			}
		}
		trees.CreateMesh(1);
	}

	//Grass
	{
		float px = 0.0f, pz = 0.0f, h = 0.0f, vr = 1, hr = 2*2;
		grass.vertices.push_back({ vec3((px - vr) * scale, h, pz * scale)            , vec2(1, 1) , GetNormal(px * scale, pz * scale) });
		grass.vertices.push_back({ vec3((px - vr) * scale, h + hr, pz * scale)        , vec2(1, 0) , GetNormal(px * scale, pz * scale) });
		grass.vertices.push_back({ vec3((px + vr) * scale, h + hr, pz * scale), vec2(0, 0) , GetNormal(px * scale, pz * scale) });
		grass.vertices.push_back({ vec3((px + vr) * scale, h, pz * scale)    , vec2(0, 1) , GetNormal(px * scale, pz * scale) });

		grass.vertices.push_back({ vec3((px)*scale, h, (pz - vr) * scale)            , vec2(1, 1) , GetNormal(px * scale, pz * scale) });
		grass.vertices.push_back({ vec3((px)*scale, h + hr, (pz - vr) * scale)        , vec2(1, 0) , GetNormal(px * scale, pz * scale) });
		grass.vertices.push_back({ vec3((px)*scale, h + hr, (pz + vr) * scale), vec2(0, 0) , GetNormal(px * scale, pz * scale) });
		grass.vertices.push_back({ vec3((px)*scale, h, (pz + vr) * scale)    , vec2(0, 1) , GetNormal(px * scale, pz * scale) });

		GLuint l = 0;
		grass.indices.insert(grass.indices.end(), { l,l + 1,l + 2,l,l + 2,l + 3 });
		grass.indices.insert(grass.indices.end(), { l + 4,l + 5,l + 6,l + 4,l + 6,l + 7 });
		
		int range = config.vegetation;
		for (int i = 0; i < range; ++i) {
			float px = Random(0.0f, 1024.0f);
			float pz = Random(0.0f, 1024.0f);
			float py = GetHeight(px, pz);
			vec3 Col = GetCol(px, pz);
			if (Col.g > Col.b)
				grass.instancePos.push_back(vec3(px * config.LandscapeVerticalScale, py, pz* config.LandscapeVerticalScale));
		}
		grass.CreateMesh(2);
	}

	//Points
	/*GLuint pVAO, pVBO;
	glGenVertexArrays(1, &pVAO);
	glGenBuffers(1, &pVBO);
	glBindVertexArray(pVAO);

	glBindBuffer(GL_ARRAY_BUFFER, pVBO);
	glBufferData(GL_ARRAY_BUFFER, instancePos2.size() * sizeof(vec3), instancePos2.data(), GL_DYNAMIC_DRAW);

	glEnableVertexAttribArray(0);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(vec3), (void*)0);*/

#pragma endregion

#pragma region MainLoop
	//----------------Loop-----------------//

	while (!program_exit) {
		Update();

		//glViewport(0, 0, shadowMapWidth, shadowMapHeight);
		//glBindFramebuffer(GL_FRAMEBUFFER, shadowMapFBO);
		//glClear(GL_DEPTH_BUFFER_BIT);
		shader->Bind();
		window->Clear();

		glEnable(GL_CULL_FACE);
		glEnable(GL_DEPTH_TEST);
		landscape.Draw();
		//landscape.DrawWire();

		glDisable(GL_CULL_FACE); //tree & grass usese billboarding
		trees.Draw();
		grass.Draw();

		//glBindFramebuffer(GL_FRAMEBUFFER, 0);

		/*glDisable(GL_DEPTH_TEST);
		glBindVertexArray(pVAO);
		SelectResource(-2);
		glDrawArrays(GL_POINTS, 0, instancePos2.size());*/

		window->Output();
		fpsCounter.update();
	}
#pragma endregion

#pragma region End
	SDL_SetRelativeMouseMode(SDL_FALSE);
	//EndNetwork();
	SDL_Quit();
	return 0;
#pragma endregion

}

#pragma region UpdateFunction
void Update() {
	static SDL_Event event;
	static bool mouse_hide = config.HideMouse;
	static vec3 camDir, oldCamDir, camMove;
	static bool flight = config.Flying;
	static Uint32 frameTick = 0, lastFrameTick = 0, updateTick = 0, lastUpdateTick = 0;
	static int shaderDebug = 0, shaderDebugCount = config.ShaderDebugCount;
	static Camera camera(Transformation(vec3(1024 / 2, 0, 1024 / 2)), glm::perspective(glm::radians(70.0f), window->Width / float(window->Height), 0.4f, 1000.0f));
	static float deltaTime, delta;
	//Get delta
	frameTick = SDL_GetTicks64();
	deltaTime = (frameTick - lastFrameTick)/1000.0f;
	delta = 16.666f / (frameTick - lastFrameTick);
	lastFrameTick = frameTick;

	//Events
	while (SDL_PollEvent(&event)) {
		if (event.type == SDL_QUIT) {
			program_exit = true;
		}
	}

	GetInput();
	//UpdateNetwork();

	float degreeToRadian = 1.0f / 57.2957795f;
	float speed = 4 * (5 + 15 * keyboard[SDL_SCANCODE_LSHIFT]);
	int dx = 0, dy = 0;
	SDL_GetRelativeMouseState(&dx, &dy);
	if (!mouse_hide) {
		dx = 0;
		dy = 0;
	}

	camDir.x += (dx) * deltaTime * delta;
	camDir.y -= (dy) * deltaTime * delta;
	camDir.z += (keyboard[SDL_SCANCODE_E] - keyboard[SDL_SCANCODE_Q]) * deltaTime;
	if (isnan(camDir.x) || isnan(camDir.y)) {
		camDir = oldCamDir;
	}
	else {
		camera.m_Transformation.Rotation = glm::angleAxis(camDir.x, vec3(0, -1, 0)) * glm::angleAxis(camDir.y, vec3(1, 0, 0)) * glm::angleAxis(camDir.z, vec3(0, 0, -1));
	}
	oldCamDir = camDir;

	glm::mat3 camRot = glm::toMat3(glm::conjugate(camera.m_Transformation.Rotation));
	vec3 camMoveVector = (4 * (5 + 15 * keyboard[SDL_SCANCODE_LSHIFT]) * deltaTime * vec3((keyboard[SDL_SCANCODE_D] - keyboard[SDL_SCANCODE_A]), (keyboard[SDL_SCANCODE_SPACE] - keyboard[SDL_SCANCODE_C]), (keyboard[SDL_SCANCODE_S] - keyboard[SDL_SCANCODE_W])) * camRot);
	camMove += (camMoveVector - camMove) * 5.0f * deltaTime;

	if (!flight) {
		camMove.y = -120.0f * deltaTime;
		if (keyboard[SDL_SCANCODE_SPACE]) {
			camMove.y = 0.5f;
		}
	}
	camera.m_Transformation.Position += camMove;
	//ivec3 camChunk = GetChunkFromPos(camera.m_Transformation.Position);
	//std::cout << VecToStr(camChunk) << endl;


	if (keyboard[SDL_SCANCODE_ESCAPE]){ program_exit = true; }
	if (keyboard[SDL_SCANCODE_G]){ 
		flight = !flight; 
	}
	if (keyboard[SDL_SCANCODE_F]){ 
		camera.m_Transformation.Position = vec3(1024 / 2, 0, 1024 / 2);
		camDir = vec3(0);
		camera.m_Transformation.Rotation = glm::angleAxis(camDir.x, vec3(0, -1, 0)) * glm::angleAxis(camDir.y, vec3(1, 0, 0)) * glm::angleAxis(camDir.z, vec3(0, 0, -1));
	}

	float height = GetHeight(camera.m_Transformation.Position.x, camera.m_Transformation.Position.z);
	if (camera.m_Transformation.Position.y < height + 2) camera.m_Transformation.Position.y = height + 2;

	/*static ivec3 OcamChunk = ivec3(1000);
	if ( OcamChunk.x != camChunk.x || OcamChunk.y != camChunk.y || OcamChunk.z != camChunk.z) {
		int nTrees = chunk[camChunk.x][camChunk.y][camChunk.z].Trees.size();
		cout << "chunk changed, n(trees) = " << nTrees << endl;
		if (nTrees > 0) {
			for (int i = 0; i < chunk[camChunk.x][camChunk.y][camChunk.z].Trees.size(); ++i) {
				trees.instancePos.erase(trees.instancePos.begin() + chunk[camChunk.x][camChunk.y][camChunk.z].Trees[i]);
				if (IsPointInBoundingVolume(chunk[camChunk.x][camChunk.y][camChunk.z].Trees[i], camera.m_Transformation.Position)) {
					camera.m_Transformation.Position -= camMove;
					break;
				}
			}
			chunk[camChunk.x][camChunk.y][camChunk.z].Trees.clear();
			cout << "Total Trees = " << trees.instancePos.size() << endl;
			trees.Update();
		}
		OcamChunk = camChunk;
	}*/
	
	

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
				SDL_WarpMouseInWindow(window->Display, window->Width / 2, window->Height / 2);
				SDL_SetRelativeMouseMode(SDL_FALSE);
				mouse_hide = false;
			}
		}
	}

	if (keyboard[SDL_SCANCODE_K])
	{
		updateTick = SDL_GetTicks();
		float tickDiff = updateTick - lastUpdateTick;
		if (tickDiff >= 200) {
			lastUpdateTick = updateTick;
			shaderDebug++;
			if (shaderDebug > shaderDebugCount) {
				shaderDebug = 0;
			}
			shader->SetUniform("debug", shaderDebug);
		}
	}

	//Shader Updates
	shader->SetUniform("time", (GLfloat)SDL_GetTicks() / 1000.0f);
	shader->SetUniform("cam", camera.m_Transformation.Position);
	shader->SetUniform("sunDir", glm::normalize(vec3(1, 1, 1)));
	shader->SetUniform("u_WVP", camera.GetViewProjection());
}
#pragma endregion

