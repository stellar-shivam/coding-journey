#pragma once
#include <SDL2/SDL.h>
#include <GL/glew.h>
#include <iostream>
#include <string>
using namespace std;

static const char* GetString(GLenum name)
{
	auto text = (const char*)glGetString(name);
	return text ? text : "(null)";
}

static int GetInt(GLenum name)
{
	GLint value;
	glGetIntegerv(name, &value);
	return value;
}

class Window
{
public:
	uint32_t Width, Height;
	SDL_Window* Display;
	SDL_GLContext Context;
	SDL_Renderer* Renderer;
public:
	Window(uint32_t width, uint32_t height, const string& title, bool fullscreen, bool vsync) : Width(width), Height(height)
	{
		//Attributes
		SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3); 
		SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
		SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
		SDL_GL_SetAttribute(SDL_GL_RED_SIZE, 8);
		SDL_GL_SetAttribute(SDL_GL_GREEN_SIZE, 8);
		SDL_GL_SetAttribute(SDL_GL_BLUE_SIZE, 8);
		SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE, 8);
		SDL_GL_SetAttribute(SDL_GL_BUFFER_SIZE, 32);
		SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);

		//SDL_SetHint(SDL_HINT_RENDER_DRIVER, "opengl");

		//Window
		Uint32 flag = (SDL_RENDERER_PRESENTVSYNC * vsync) | (SDL_WINDOW_FULLSCREEN_DESKTOP * fullscreen);
		Display = SDL_CreateWindow(title.c_str(), SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, width, height, SDL_WINDOW_OPENGL | flag);
		if (Display == nullptr) 
		{ 
			std::cout << "SDL_CreateWindow Error: " << SDL_GetError() << std::endl; 
			SDL_Quit();
		}

		//OpenGL Context
		Context = SDL_GL_CreateContext(Display);
		if (Context == nullptr){ 
			std::cout << "SDL_GL_CreateContext Error: " << SDL_GetError() << std::endl; 
			SDL_DestroyWindow(Display);
			SDL_Quit();
		}
		

		//SDL Renderer
		Renderer = SDL_CreateRenderer(Display, -1, SDL_RENDERER_ACCELERATED);
		if (Renderer == nullptr) 
		{ 
			std::cout << "SDL_CreateRenderer Error: " << SDL_GetError() << std::endl; 
			SDL_GL_DeleteContext(Context); 
			SDL_DestroyWindow(Display); 
			SDL_Quit(); 
		}

		glewExperimental = GL_TRUE;
		if (glewInit() != GLEW_OK) {
			cout << "Glew Init failed!" << endl;
			SDL_GL_DeleteContext(Context);
			SDL_DestroyWindow(Display);
			SDL_Quit();
		}

		cout
			<< "OpenGL Vendor: " << GetString(GL_VENDOR)
			<< "\nOpenGL Renderer: " << GetString(GL_RENDERER)
			<< "\nOpenGL Version: " << GetString(GL_VERSION)
			<< "\nOpenGL Shading Language: "
			<< GetString(GL_SHADING_LANGUAGE_VERSION)
			<< "\nOpenGL Max Texture Size: " << GetInt(GL_MAX_TEXTURE_SIZE)
			<< '\n';

		if (vsync)
			SDL_GL_SetSwapInterval(1);
	}
	~Window() {
		SDL_DestroyRenderer(Renderer);
		SDL_GL_DeleteContext(Context);
		SDL_DestroyWindow(Display);
	}

	inline void Clear() {
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	}

		// Reset OpenGL state 
		/*glBindVertexArray(0);
		glUseProgram(0); 
		glDisable(GL_DEPTH_TEST); 
		//Set SDL renderer target 
		SDL_SetRenderTarget(Renderer, NULL); 
		// Render with SDL here... */

	inline void Output() {
		//SDL_RenderClear()
		/*SDL_SetRenderDrawColor(Renderer, 255, 0, 0, 0);
		SDL_Rect rect = { 100, 100, 200, 200 }; 
		SDL_RenderFillRect(Renderer, &rect);
		SDL_RenderPresent(Renderer);*/
		SDL_GL_SwapWindow(Display);
	}
};