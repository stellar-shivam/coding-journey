class FPSCounter {
public:
    FPSCounter() : frameCount(0), lastTime(std::chrono::high_resolution_clock::now()) {}

    void update() {
        frameCount++;
        auto currentTime = std::chrono::high_resolution_clock::now();
        std::chrono::duration<double> elapsed = currentTime - lastTime;

        if (elapsed.count() >= 1.0) {
        	if(frameCount < 10000)
            std::cout << "FPS: " << frameCount << std::endl;
            frameCount = 0;
            lastTime = currentTime;
        }
    }

private:
    int frameCount;
    std::chrono::time_point<std::chrono::high_resolution_clock> lastTime;
};

class Timer {
public:
	Timer() : startTime(std::chrono::high_resolution_clock::now()) {}
	~Timer(){
		auto stopTime = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::microseconds>(stopTime - startTime);
		std::cout << duration.count()/1000 << std::endl;
	}
 private:
 	std::chrono::time_point<std::chrono::high_resolution_clock> startTime;
};

int Random(int lower, int upper){
	return (rand() % (upper - lower + 1)) + lower;
}
