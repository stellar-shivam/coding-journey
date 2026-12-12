#pragma once

#include "GameCore/Transformation.hpp"
#define mat4 glm::mat4

class Camera
{
public:
	Camera() = default;
	Camera(const Transformation &transformation,
		   const mat4& projection) :
		m_Transformation(transformation), m_Projection(projection) {}

	void Init(const Transformation& transformation, const mat4& projection) 
	{
		m_Transformation = transformation;
		m_Projection = projection;
	}

	Transformation m_Transformation;
	mat4 m_Projection = mat4(0.0f);


	mat4 GetViewMatrix() const
	{
		mat4 positionMatrix = glm::translate(glm::identity<mat4>(), -m_Transformation.Position);
		mat4 rotationMatrix = glm::toMat4(glm::conjugate(m_Transformation.Rotation));
		mat4 scaleMatrix = glm::scale(glm::identity<mat4>(), 1.0f / m_Transformation.Scale);

		return scaleMatrix * rotationMatrix * positionMatrix;
	}

	mat4 GetViewProjection() const
	{
		return m_Projection * GetViewMatrix();
	}
};
