#pragma once
#include <SDL2/SDL.h>
#include <string>
using namespace std;

class Window
{
public:
	uint32_t m_width, m_height;
	SDL_Window* m_window;
	SDL_GLContext m_context;
public:
	Window(uint32_t width, uint32_t height, const string& title, bool fullscreen, bool vsync) : m_width(width), m_height(height)
	{
		SDL_GL_SetAttribute(SDL_GL_RED_SIZE, 8);
		SDL_GL_SetAttribute(SDL_GL_GREEN_SIZE, 8);
		SDL_GL_SetAttribute(SDL_GL_BLUE_SIZE, 8);
		SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE, 8);
		SDL_GL_SetAttribute(SDL_GL_BUFFER_SIZE, 32);
		SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);

		Uint32 flag = (SDL_RENDERER_PRESENTVSYNC * vsync) | (SDL_WINDOW_FULLSCREEN_DESKTOP * fullscreen);
		m_window = SDL_CreateWindow(title.c_str(), SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, width, height, SDL_WINDOW_OPENGL | flag);
		m_context = SDL_GL_CreateContext(m_window);

		if (vsync)
			SDL_GL_SetSwapInterval(1);

	}
	~Window() {
		SDL_GL_DeleteContext(m_context);
		SDL_DestroyWindow(m_window);
	}

	void SwapBuffers() {
		SDL_GL_SwapWindow(m_window);
	}
};