#include <iostream>
#include "vector.h"
#include "utility.h"
#include <chrono>
using namespace std;

int main(){
	int n = 3000;
	srand(static_cast<unsigned>(time(0)));
	vec3f v[n];
	float ten = 10;
	
	for (int k = 0; k < 3; ++k)
	{
		for(int i = 0; i < n; ++i){
			v[i].x = Random(-50, 50);
			v[i].y = Random(-50, 50);
			v[i].z = Random(-50, 50);
		}
		auto start = std::chrono::high_resolution_clock::now();

		float d;
	    // Code you want to time
	    for(int j = 0; j < n; ++ j)
	    for(int i = 0; i < n; ++i){
			v[i].normalize();
		}

	    auto end = std::chrono::high_resolution_clock::now();
	    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();

	    std::cout << "Time taken to add : " << duration << " milliseconds" << std::endl;
	}
    return 0;
}
