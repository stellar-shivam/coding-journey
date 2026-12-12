#pragma once
#include <chrono>
#include <iostream>

class FPSCounter {
public:
    int fps = 0;
    bool displayFPS = false;

    FPSCounter() : frameCount(0), delta(std::chrono::duration<double>::zero()), lastTime(std::chrono::high_resolution_clock::now()) {}

    void update() {
        frameCount++;
        auto currentTime = std::chrono::high_resolution_clock::now();
        delta = currentTime - lastTime;

        if (delta.count() >= 1.0) {
        	if(frameCount < 10000)
            fps = frameCount;
            if(displayFPS)
            std::cout << "FPS: " << fps << std::endl;
            
            frameCount = 0;
            lastTime = currentTime;
        }
    }

private:
    int frameCount = 0;
    std::chrono::duration<double> delta = std::chrono::duration<double>::zero();
    std::chrono::time_point<std::chrono::high_resolution_clock> lastTime;
};

class Timer {
public:
	Timer() : startTime(std::chrono::high_resolution_clock::now()) {}
	~Timer(){
		auto stopTime = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::microseconds>(stopTime - startTime);
		std::cout << duration.count() << std::endl;
	}
 private:
 	std::chrono::time_point<std::chrono::high_resolution_clock> startTime;
};

int Random(int lower, int upper){
	return (rand() % (upper - lower + 1)) + lower;
}

float Random(float lower, float upper) {
    return (rand() / float(RAND_MAX)) * (upper - lower) + lower;
}
