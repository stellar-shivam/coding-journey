#pragma once
#include <glm/glm.hpp>
#define vec2 glm::vec2
#define ivec3 glm::ivec3
#define vec3 glm::vec3
#include <string>
using namespace std;
float degreeToRadian = 1.0f / 57.29f;

class Camera {

public:
	//default values
	float speed = 0.0f;
	float walkspeed = 0.5f, sprintspeed = 1.5f, sensivity = 0.5f;
	vec3 pos = vec3(-0.1f), rot = vec3(0.01f, 0.0f, 0.0f);

	Camera(vec3 npos) : pos(npos) {}

	void Update(vec3 move, vec3 crot, bool sprint) {
		//rotate
		crot.y = -crot.y;
		rot += crot*sensivity;
		if (rot.y > 90) rot.y = 90;
		else if (rot.y < -90) rot.y = -90;

		//speed
		speed += ((sprint ? sprintspeed : walkspeed) - speed) * 0.4;

		//move
		move *= speed;
		pos.x += move.z * sin(rot.x * degreeToRadian) + move.x * sin((rot.x + 90.0f) * degreeToRadian);
		pos.z += move.z * cos(rot.x * degreeToRadian) + move.x * cos((rot.x + 90.0f) * degreeToRadian);
		pos.y += move.y;
	}
};