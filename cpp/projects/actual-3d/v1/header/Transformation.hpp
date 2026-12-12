#pragma once
#define GLM_ENABLE_EXPERIMENTAL

#include <glm/glm.hpp>
#include <glm/gtx/quaternion.hpp>
#define vec2 glm::vec2
#define vec3 glm::vec3
#define quat glm::quat
#define mat4 glm::mat4

class Transformation
{
private:
public:
	Transformation(const vec3& position = vec3(0,0,0),
				   const quat& rotation = quat(1,0,0,0),
				   const vec3& scale    = vec3(1,1,1)) :
		Position(position), Rotation(rotation), Scale(scale) {}

	vec3 Position;
	quat Rotation;
	vec3 Scale;

	void Rotate(const quat& rotation) {
		Rotation = glm::normalize(rotation * Rotation);
	}

	mat4 ToMatrix() const
	{
		mat4 positionMatrix = glm::translate(glm::identity<mat4>(), Position);
		mat4 rotationMatrix = glm::toMat4(Rotation);
		mat4 scaleMatrix    = glm::scale(glm::identity<mat4>(), Scale);

		return positionMatrix * rotationMatrix * scaleMatrix;
	}
};