#pragma once
#include "GameSpec/Ray.hpp"
#include "GameCore/MeshAdvance.hpp"

struct Entity {
	int id;
	vec3 pos;

	bool InRange(vec3 p) {
		float dist = sqrt(pow((pos.x - p.x), 2) + pow((pos.y - p.y), 2) + pow((pos.z - p.z), 2));
		if (dist < 2)
			return true;
		else
			return false;
	}

	bool InRange(Ray r) {
		float skip = 1;
		vec3 p(0);
		for (float i = 0; i < r.length; i += skip) {
			p = vec3(r.x, r.y, r.z) + vec3(r.dx, r.dy, r.dz) * i;
			//float dist = sqrt(pow((pos.x - p.x), 2) + pow((pos.y - p.y), 2) + pow((pos.z - p.z), 2));
			float dist = glm::length(pos - p);
			if (dist < 2)
				return true;
			else
				return false;
		}
		
	}
};