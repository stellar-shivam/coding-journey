#pragma once
struct Ray {
	float x, y, z;
	float dx, dy, dz;
	float length;

    Ray() = default;

	Ray(vec3 Pos, vec3 Dir, float l) : x(Pos.x), y(Pos.y), z(Pos.z), dx(Dir.x), dy(Dir.y), dz(Dir.z), length(l) {}

    void normalize() {
        float l = std::sqrt(dx * dx + dy * dy + dz * dz);
        if (l != 0) {
            dx /= l;
            dy /= l;
            dz /= l;
        }
    }
};