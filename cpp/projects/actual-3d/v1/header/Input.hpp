#pragma once
#include <SDL2/SDL.h>
using namespace std;

struct Mouse {
	int x, y;
	bool LButton, RButton;

	void Update() {
		Uint32 MouseButtons{ SDL_GetMouseState(&x, &y) };
		LButton = MouseButtons & SDL_BUTTON_LMASK;
		RButton = MouseButtons & SDL_BUTTON_RMASK;
	}
};

Mouse mouse;
const Uint8* keyboard;

struct ActionController {
	int dx, dy;
	bool leftAction, rightAction, jump, sprint, crouch;

	void Update() {
		dx = keyboard[SDL_SCANCODE_D] - keyboard[SDL_SCANCODE_A];
		dy = keyboard[SDL_SCANCODE_W] - keyboard[SDL_SCANCODE_S];
		leftAction = mouse.LButton;
		rightAction = mouse.RButton;
	}
};

ActionController playerController;

void GetInput() {
	mouse.Update();
	keyboard = SDL_GetKeyboardState(NULL);
	playerController.Update();
}
