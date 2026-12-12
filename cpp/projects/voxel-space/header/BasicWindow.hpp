#pragma once
#include <SDL2/SDL.h>
using namespace std;

struct BasicWindow {
	SDL_Window* window;
	SDL_Renderer* renderer;
	int w, h;

	void Create(const char* title, int nw, int nh) {
		window = SDL_CreateWindow(title, SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED, nw, nh, SDL_WINDOW_SHOWN);
		renderer = SDL_CreateRenderer(window, -1, 0);
		w = nw;
		h = nh;
	}

	void Clear(int r, int g, int b) {
		SDL_SetRenderDrawColor(renderer, r, g, b, 255);
		SDL_RenderClear(renderer);
	}

	void Display() {
		SDL_RenderPresent(renderer);
	}
};

BasicWindow basicWindow;