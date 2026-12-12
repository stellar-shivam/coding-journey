#include "GameCore/Utility.hpp"
#include <string>
#include <glm/glm.hpp>
using namespace std;

void LogConsole(string msg) {
#if LogOutput
    std::cout << msg << std::endl;
#endif
}

int Random(int lower, int upper) {
    return (rand() % (upper - lower + 1)) + lower;
}

float Random(float lower, float upper) {
    return (rand() / float(RAND_MAX)) * (upper - lower) + lower;
}

uint32_t PCG_Hash(uint32_t input) {
    uint32_t state = input * 747796405u + 2891336453u;
    uint32_t word = ((state >> ((state >> 28u) + 4u)) ^ state) * 277803737u;
    return (word >> 22u) ^ word;
}

float FastRandom(float lower, float upper) {
    static uint32_t seed = 0;
    seed *= 9;
    seed += 3;
    float rand = PCG_Hash(seed) / (float)UINT32_MAX; //0 - 1
    return lower + (upper - lower) * rand;
}
#if PROGRAM_3D
vec3 Normalize(vec3 v) {
    float l = sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
    if (l == 0.0f) return v;
    v.x /= l;
    v.y /= l;
    v.z /= l;
    return v;
}
string VecToStr(vec3 myVec) {
    string str;
    str = "(" + to_string(myVec.x) + ", " + to_string(myVec.y) + ", " + to_string(myVec.z) + ")";
    return str;
}

string VecToStr(ivec3 myVec) {
    string str;
    str = "(" + to_string(myVec.x) + ", " + to_string(myVec.y) + ", " + to_string(myVec.z) + ")";
    return str;
}
#endif
