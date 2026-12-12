#define GLEW_STATIC
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <GL/glew.h>
#include <glm/glm.hpp>
#include <iostream>
#include <thread>
#include <vector>
#include "Utility.hpp"
#include "Window.hpp"
#include "Mesh.hpp"
#include "Shader.hpp"
#undef main
using namespace std;

//GLOBAL VARIABLES---------------------------------------------------------------//
bool program_exit = false;

int shaderDebug = 0, shaderDebugLevels = 2;
shared_ptr<Shader> shader;

Window *window;
vec2 mouse_delta;
bool mouse_hide = false;
SDL_Event event;
const Uint8* keyboard;
Uint32 frameTick = 0, lastFrameTick = 0;
Uint32 updateTick = 0, lastUpdateTick = 0;
float delta;

//FUNCTIONS-----------------------------------------------------------------------------//
void Update();

int main(int argc, char** argv) {

	SDL_Init(SDL_INIT_EVERYTHING);

	if (!(IMG_Init(IMG_INIT_PNG) & IMG_INIT_PNG)) {
		std::cerr << "IMG_Init Error: " << IMG_GetError() << std::endl;
		SDL_Quit();
		return 1;
	}

	window = new Window(720/2, 720/2, "Learning Shaders", false, true);
	FPSCounter fpsCounter;
	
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
	shader->SetUniform("aspectRatio", aspectRatio);

	if(mouse_hide)
		SDL_SetRelativeMouseMode(SDL_TRUE);

	while (!program_exit) {
		Update();
		glClear(GL_COLOR_BUFFER_BIT);
		screen.Draw();
		window->SwapBuffers();
		fpsCounter.update();
	}

	SDL_SetRelativeMouseMode(SDL_FALSE);
	SDL_Quit();
	return 0;
}

void Update() {

	//Get delta
	frameTick = SDL_GetTicks();
	delta = (frameTick - lastFrameTick) / 16.0f;
	lastFrameTick = frameTick;

	//Events
	while (SDL_PollEvent(&event)) {
		if (event.type == SDL_QUIT) {
			program_exit = true;
		}
	}

	//Keyboard Events
	keyboard = SDL_GetKeyboardState(NULL);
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
				SDL_WarpMouseInWindow(window->m_window, window->m_width / 2, window->m_height / 2);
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
			if (shaderDebug > shaderDebugLevels) {
				shaderDebug = 0;
			}
			shader->SetUniform("debug", shaderDebug);
		}
	}

	//Shader Updates
	shader->SetUniform("u_time", (GLfloat)SDL_GetTicks() / 1000.0f);
}
