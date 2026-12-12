#include <iostream>
#include <cmath>
#include <SDL.h>
#include <chrono>
#undef main

using namespace std;
//GLobal Variable
SDL_Renderer *renderer = NULL;      // Pointer for the renderer
SDL_Window *window = NULL;

struct pos2d{
	int x = 0, y = 0;
};

struct gpt : pos2d{
	int diameter;
	int height;
	float curve;
};

class FPSCounter {
public:
    FPSCounter() : frameCount(0), lastTime(std::chrono::high_resolution_clock::now()) {}

    void update() {
        frameCount++;
        auto currentTime = std::chrono::high_resolution_clock::now();
        std::chrono::duration<double> elapsed = currentTime - lastTime;

        if (elapsed.count() >= 1.0) {
            std::cout << "FPS: " << frameCount << std::endl;
            frameCount = 0;
            lastTime = currentTime;
        }
    }

private:
    int frameCount;
    std::chrono::time_point<std::chrono::high_resolution_clock> lastTime;
};

int main(int argc, char * argv[]){
	int SCREEN_WIDTH = 1280/2, SCREEN_HEIGHT = 720/2; 
    
	SDL_Init(SDL_INIT_VIDEO);       // Initializing SDL as Video
    SDL_CreateWindowAndRenderer(SCREEN_WIDTH, SCREEN_HEIGHT, 0, &window, &renderer);
    SDL_Event event;    // Event variable
    const Uint8* keyboard = SDL_GetKeyboardState(NULL); 
    pos2d pt2;
    pt2.x = 300, pt2.y = 300;
	gpt pt;
	pt.x = 300, pt.y = 50, pt.diameter = 100, pt.curve = 1.2, pt.height = 50;
	float dist = 0;
	float t = 0;
	FPSCounter fpsCounter;
	
	int heightmap [100];
	for (int i = 0; i < 100; i++){
		heightmap [i] = 50;
	}
	
	while(!(event.type == SDL_QUIT || keyboard[SDL_SCANCODE_ESCAPE])){
		SDL_PollEvent(&event);  // Catching the poll event.
		keyboard = SDL_GetKeyboardState(NULL);
		fpsCounter.update();
		t+= 0.05;
		pt2.x += (keyboard[SDL_SCANCODE_D] - keyboard[SDL_SCANCODE_A]);
		if (pt.diameter < 1)
			pt.diameter = 1;
		pt2.y -= (keyboard[SDL_SCANCODE_W] - keyboard[SDL_SCANCODE_S]);
		pt.x += (keyboard[SDL_SCANCODE_RIGHT] - keyboard[SDL_SCANCODE_LEFT])*2;
		pt.curve += (keyboard[SDL_SCANCODE_UP] - keyboard[SDL_SCANCODE_DOWN])*0.1;
		if (pt.curve < 0.5)
			pt.curve = 0.5;
		else if (pt.curve > 4)
			pt.curve = 4;
		
	    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
	    SDL_RenderClear(renderer);      // Clear the newly created window
	    
	    SDL_SetRenderDrawColor(renderer, 255, 0, 0, 255);
	    if(true)
		for (int x = 0; x < 10; x++){
			for (int z = 1; z < 10; z++){
				SDL_RenderDrawPoint(renderer, x/z, heightmap[(z-1)*10 + x]/z);
			}
		}
		
		SDL_SetRenderDrawColor(renderer, 255, 255, 1, 255);
		if(false)
		for (int x = 0; x < SCREEN_WIDTH; x++){
			dist = abs(pt.x - x);
			if (dist > pt.diameter)
				SDL_RenderDrawLine(renderer, x, SCREEN_HEIGHT, x, 200);
			else
				SDL_RenderDrawLine(renderer, x, SCREEN_HEIGHT, x, 200 - (1 - pow(dist/pt.diameter, pt.curve)) * pt.height);
		}
		SDL_SetRenderDrawColor(renderer, 0, 255, 0, 255);
		if(false)
		for (int x = 0; x < SCREEN_WIDTH; x++){
			dist = abs(pt.x - x);
			if (dist > pt.diameter)
				SDL_RenderDrawLine(renderer, x, SCREEN_HEIGHT, x, 250);
			else
				SDL_RenderDrawLine(renderer, x, SCREEN_HEIGHT, x, 250 - (1 - pow(dist/pt.diameter, pt.curve)) * pt.height);
		}
		
		SDL_Rect r1 = {pt.x, pt.y, 10, 10};
		//SDL_RenderDrawRect(renderer, &r1);
		
		if(false)
		for (int x = 0; x < SCREEN_WIDTH; x++){
			for (int y = 0; y < SCREEN_HEIGHT; y++){
				dist = sqrt(pow(pt2.x - x, 2) + pow(pt2.y - y, 2));
				if (dist < 100)
					SDL_RenderDrawPoint(renderer, x, y);
			}
		}
		
		int x = 0, y = 0, z = 0;
		SDL_SetRenderDrawColor(renderer, 0, 255, 0, 255);
		if(false)
		for (int i = 0; i < 10*10; i++){
			x = i%10;
			y = heightmap[i];
			z = (i/10);
			if(z > 0){
				SDL_RenderDrawPoint(renderer, (float)x/z*200, (float)y/z * 10);
				if (i == 31)
				cout << (float)x/z*200 << " ," << (float)y/z << endl;
			}
		}
		
		if(false)
		for (int i = 0; i < SCREEN_WIDTH*SCREEN_HEIGHT; i++){
			y = (i/SCREEN_WIDTH);
			x = i%SCREEN_WIDTH;
			dist = sqrt(pow(pt2.x - x, 2) + pow(pt2.y - y, 2));
			if (dist < 100)
				SDL_RenderDrawPoint(renderer, x, y);
		}
	    SDL_RenderPresent(renderer);    // Reflects the changes done in the
	    //SDL_Delay(100);
	}
    
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();

}
