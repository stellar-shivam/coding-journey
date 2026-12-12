#pragma once
#include <SDL2/SDL.h>
#include <vector>
#include "BasicWindow.hpp"
#include "BasicInput.hpp"
#include <unordered_map>
#include <string>
using namespace std;

int focusedUI = -1;

struct Color {
	uint8_t r, g, b;
};

Color UIBG = {0,0,0};
Color UIFG = {0,255,0};

struct Slider {
	SDL_Rect region;
	float value;
	int i;
	int sens = 4;
	int padding = 4;

	void Update() {
		//if (mouse.x + sens > region.x && mouse.y + sens > region.y && mouse.x - sens < region.x + region.w && mouse.y - sens < region.y + region.h && mouse.LButton)
		//{
			value = float(mouse.x - region.x) / region.w;
			if (value < 0) value = 0;
			else if (value > 1) value = 1;
		//}
	}

	void CheckFocus() {
		if (mouse.x > region.x && mouse.y > region.y && mouse.x < region.x + region.w && mouse.y < region.y + region.h && mouse.LButton) {
			focusedUI = i;
		}
	}

	void Render() {
		SDL_SetRenderDrawColor(basicWindow.renderer, UIBG.r, UIBG.g, UIBG.b, 255);
		SDL_RenderFillRect(basicWindow.renderer, &region);
		SDL_SetRenderDrawColor(basicWindow.renderer, UIFG.r, UIFG.g, UIFG.b, 255);
		SDL_Rect regionFill = { region.x + padding, region.y + padding, int(value * (region.w - padding * 2)), region.h - padding * 2 };
		SDL_RenderFillRect(basicWindow.renderer, &regionFill);
	}
};
vector <Slider> slider;
unordered_map <string, int> sliderMap;

void CreateSlider(string name, int x, int y, int w, int h, float value) {
	int idx = slider.size();
	sliderMap[name] = idx;
	slider.push_back({{x, y, w, h}, value, idx});
}

float GetSliderValue(string name) {
	return slider[sliderMap[name]].value;
}

void UpdateUI() {
	if (focusedUI == -1) {
		for (int i = 0; i < slider.size(); ++i) {
			slider[i].CheckFocus();
		}
	}
	
	if (focusedUI > -1) {
		slider[focusedUI].Update();
	}

	if (!mouse.LButton) {
		focusedUI = -1;
	}
}

void RenderUI() {
	for (int i = 0; i < slider.size(); ++i) {
		slider[i].Render();
	}
}