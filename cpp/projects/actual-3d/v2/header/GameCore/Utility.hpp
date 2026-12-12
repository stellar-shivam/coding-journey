#pragma once
#include <chrono>
#include <iostream>
#include <string>
#include <glm/glm.hpp>
#include "GameCore/Macros.hpp"
using namespace std;

void LogConsole(string msg);

class FPSCounter {
public:
    int fps = 0;
    bool DisplayFPSOnConsole = false;

    FPSCounter() : frameCount(0), delta(std::chrono::duration<double>::zero()), lastTime(std::chrono::high_resolution_clock::now()) {}

    void update() {
        frameCount++;
        auto currentTime = std::chrono::high_resolution_clock::now();
        delta = currentTime - lastTime;

        if (delta.count() >= 1.0) {
        	if(frameCount < 10000)
            fps = frameCount;
            if (DisplayFPSOnConsole)
                LogConsole("FPS: " + to_string(fps));
            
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
        LogConsole("Timer" + to_string(duration.count()));
	}
 private:
 	std::chrono::time_point<std::chrono::high_resolution_clock> startTime;
};

int Random(int lower, int upper);


float Random(float lower, float upper);

uint32_t PCG_Hash(uint32_t input);

float FastRandom(float lower, float upper);

#if PROGRAM_3D
vec3 Normalize(vec3 v);
string VecToStr(vec3 myVec);
string VecToStr(ivec3 myVec);
#endif
