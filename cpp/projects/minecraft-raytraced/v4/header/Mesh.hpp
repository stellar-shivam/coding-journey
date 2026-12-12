#pragma once
#include <GL/glew.h>
#include <glm/glm.hpp>
#include <vector>
#define vec2 glm::vec2
#define ivec3 glm::ivec3
#define vec3 glm::vec3
using namespace std;

class Mesh {
private:
	GLuint m_vaoID;
	GLuint m_vboID;
	size_t m_vertexCount;
public:
	Mesh(const vector<vec3>& vertices) : m_vertexCount(vertices.size()) {
		glGenVertexArrays(1, &m_vaoID);
		glBindVertexArray(m_vaoID);

		glGenBuffers(1, &m_vboID);
		glBindBuffer(GL_ARRAY_BUFFER, m_vboID);
		glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(vec3), vertices.data(), GL_STATIC_DRAW);

		glEnableVertexAttribArray(0);
		glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(vec3), (void*)0);
	}

	~Mesh() {
		glDeleteBuffers(1, &m_vboID);
		glDeleteVertexArrays(1, &m_vaoID);
	}

	void Draw() {
		glBindVertexArray(m_vaoID);
		glDrawArrays(GL_TRIANGLES, 0, m_vertexCount);
	}
};