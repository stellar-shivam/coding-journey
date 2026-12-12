#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include "Utility.hpp"
#include "BasicWindow.hpp"
#include "BasicUI.hpp"
#include "BasicInput.hpp"
#include <iostream>
#include <thread>
#include <vector>
#include <glm/glm.hpp>
/*/#define GLEW_STATIC
#include <GL/glew.h>
#include "Window.hpp"
#include "Mesh.hpp"
#include "Shader.hpp"*/
#undef main
using namespace std;

//GLOBAL VARIABLES---------------------------------------------------------------//
bool program_exit = false;

/*int shaderDebug = 0, shaderDebugLevels = 2;
shared_ptr<Shader> shader;
Window *window;*/

//vec2 mouse_delta;
bool mouse_hide = false;
SDL_Event event;
Uint32 frameTick = 0, lastFrameTick = 0;
Uint32 updateTick = 0, lastUpdateTick = 0;
float delta;
const float degreeToRad = 3.1415f / 180.0f;
SDL_Surface* surface;
SDL_Surface* surface2;
uint8_t* pixelArray;
uint8_t* pixelArray2;

vec2 cam = vec2(200,200);
float camdir, camh = 50, campitch = 0; 

//FUNCTIONS-----------------------------------------------------------------------------//
void Update();

uint8_t GetHeight(float x, float y) {
	// x /= 10;
	// y /= 10;
	if (x >= 0 && x < 1024 && y >= 0 && y < 1024) {
		return pixelArray[(int)y * surface->pitch + (int)x * surface->format->BytesPerPixel + 0];
	}
}

Color GetCol(float x, float y) {
	// x /= 10;
	// y /= 10;
	Color col = {0,0,0};
	if (x >= 0 && x < 1024 && y >= 0 && y < 1024) {
		 col.r = pixelArray2[(int)y * surface2->pitch + (int)x * surface2->format->BytesPerPixel + 0];
		 col.g = pixelArray2[(int)y * surface2->pitch + (int)x * surface2->format->BytesPerPixel + 1];
		 col.b = pixelArray2[(int)y * surface2->pitch + (int)x * surface2->format->BytesPerPixel + 2];
		return col;
	}
	return { 0, 0, 255 };
}

int ProjHeight(float h, float depth) {
	float rh = depth * sin(campitch) + h * cos(campitch);
	float pd = depth * cos(campitch) - h * sin(campitch); 
	int ph = (camh - rh ) * 1000 / pd;
	if (ph < 0) ph = 0;
	else if (ph > basicWindow.h) ph = basicWindow.h;
	return ph;
}

int main(int argc, char** argv) {

	SDL_Init(SDL_INIT_EVERYTHING);

	if (!(IMG_Init(IMG_INIT_PNG) & IMG_INIT_PNG)) {
		std::cerr << "IMG_Init Error: " << IMG_GetError() << std::endl;
		SDL_Quit();
		return 1;
	}

	basicWindow.Create("Test", 1280,720);

	surface = IMG_Load("resource/images/testd.png");
	surface2 = IMG_Load("resource/images/test.png");
	pixelArray = (uint8_t*)surface->pixels;
	pixelArray2 = (uint8_t*)surface2->pixels;
	//SDL_Texture* texture = SDL_CreateTextureFromSurface(basicWindow.renderer, surface2);
	//SDL_Rect map = {0, 0, 1024, 1024};

	FPSCounter fpsCounter;

	UIBG = { 255,255,255 };

	CreateSlider("zfar", 20 + 120 * 0, basicWindow.h - 51, 100, 30, 1);
	CreateSlider("fov", 20 + 120 * 1, basicWindow.h - 51, 100, 30, 0.3);
	CreateSlider("nRay", 20 + 120 * 2, basicWindow.h - 51, 100, 30, 1);

	/*window = new Window(1280 / 2, 720 / 2, "Learning Shaders", false, true);
	
	glewExperimental = GL_TRUE;
	if (glewInit() != GLEW_OK) {
		cout << "Glew Init failed!" << endl;
	}
	
	glClearColor(0.0f, 0.0f, 0.0f, 1.0f);

	vector <vec3> vertices =
	{
		vec3(-1, -1, 0),
		vec3(-1, 1, 0),
		vec3(1, 1, 0),
		vec3(1, 1, 0),
		vec3(1, -1, 0),
		vec3(-1, -1, 0)
	};

	Mesh screen(vertices);

	shader = Shader::Load("vertexShader.vert", "fragmentShader.frag");
	shader->Bind();

	float aspectRatio = (float)window->m_height / window->m_width;
	shader->SetUniform("aspectRatio", aspectRatio);*/

	if(mouse_hide)
		SDL_SetRelativeMouseMode(SDL_TRUE);

	while (!program_exit) {
		Update();
		basicWindow.Clear(0, 144, 255);
		//SDL_RenderCopy(basicWindow.renderer, texture, NULL, &map);

		ivec2 icam = ivec2(cam);
		float zfar = GetSliderValue("zfar") * 300;
		float fov = GetSliderValue("fov") * 180 * degreeToRad;
		int nRay = GetSliderValue("nRay") * 1280;
		float nStep = 10;
		float dfov = fov / nRay;
		//camh = GetHeight(cam.x, cam.y) + 1;

		SDL_SetRenderDrawColor(basicWindow.renderer, 255, 0, 0, 255);
		SDL_RenderDrawPoint(basicWindow.renderer, icam.x, icam.y);

		for (float i = -fov / 2; i < fov / 2; i += dfov) {
			int pheight = 0, maxheight = basicWindow.h;

			for (float j = 1; j < zfar; j += nStep ) {
				float z = j * cos(i/2);
				float vx = icam.x + cos(camdir + i) * j;
				float vy = icam.y - sin(camdir + i) * j;
				
				int height = GetHeight(vx, vy);
				pheight = ProjHeight(height, z);
				
				if (pheight < maxheight) {
					Color color = GetCol(vx, vy);
					color.r *= 1 - (j / zfar);
					color.g *= 1 - (j / zfar);
					color.b *= 1 - (j / zfar);
					SDL_SetRenderDrawColor(basicWindow.renderer, color.r, color.g, color.b, 255);
					int screenX = (1 - (i + fov / 2 + dfov/2) / fov) * basicWindow.w;
					SDL_RenderDrawLine(basicWindow.renderer, screenX, maxheight, screenX, pheight);
					maxheight = pheight;
				}
			}
		}

		RenderUI();
		/*glClear(GL_COLOR_BUFFER_BIT);
		screen.Draw();
		window->SwapBuffers();*/
		basicWindow.Display();
		fpsCounter.update();
	}

	SDL_SetRelativeMouseMode(SDL_FALSE);
	SDL_Quit();
	return 0;
}

void Update() {

	//Get delta
	frameTick = SDL_GetTicks();
	delta = (frameTick - lastFrameTick) / 16.6667f;
	lastFrameTick = frameTick;

	//Events
	while (SDL_PollEvent(&event)) {
		if (event.type == SDL_QUIT) {
			program_exit = true;
		}
	}

	GetInput();
	UpdateUI();

	camdir -= (keyboard[SDL_SCANCODE_E] - keyboard[SDL_SCANCODE_Q]) * delta * 0.1;

	cam.x += (cos(camdir) * playerController.dy - cos(camdir + 90 * degreeToRad) * playerController.dx) * 5 * delta;
	cam.y += (-sin(camdir) * playerController.dy + sin(camdir + 90 * degreeToRad) * playerController.dx) * 5 * delta;
	camh += (keyboard[SDL_SCANCODE_SPACE] - keyboard[SDL_SCANCODE_C]) * 5 * delta;
	campitch -= (keyboard[SDL_SCANCODE_R] - keyboard[SDL_SCANCODE_F]) * 0.01 * delta;
	
	//Keyboard Events
	if (keyboard[SDL_SCANCODE_ESCAPE])
	{
		program_exit = true;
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
				//SDL_WarpMouseInWindow(window->m_window, window->m_width / 2, window->m_height / 2);
				SDL_SetRelativeMouseMode(SDL_FALSE);
				mouse_hide = false;
			}
		}
	}

	/*if (keyboard[SDL_SCANCODE_K])
	{
		updateTick = SDL_GetTicks();
		float tickDiff = updateTick - lastUpdateTick;
		if (tickDiff >= 200) {
			lastUpdateTick = updateTick;
			shaderDebug++;
			if (shaderDebug > shaderDebugLevels) {
				shaderDebug = 0;
			}
			//shader->SetUniform("debug", shaderDebug);
		}
	}
	Shader Updates
	shader->SetUniform("time", (GLfloat)SDL_GetTicks() / 1000.0f);*/
}

/*
* linker
glew32s.lib
SDL2.lib
SDL2main.lib
SDL2test.lib
SDL2_image.lib
OpenGL32.lib*/
