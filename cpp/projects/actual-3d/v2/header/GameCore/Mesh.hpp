#pragma once
#include <GL/glew.h>
#include <glm/glm.hpp>
#include <vector>
#include "Shader.hpp"
#define vec2 glm::vec2
#define ivec3 glm::ivec3
#define vec3 glm::vec3
using namespace std;

void SelectResource(int id);

struct Vertex
{
	Vertex(const vec3& position, const vec2& texCoord, const vec3& normal) :
		Position(position), TexCoord(texCoord), Normal(normal) {}

	vec3 Position;
	vec2 TexCoord;
	vec3 Normal;
};

class Mesh { 
private:
	GLuint m_vaoID;
	GLuint m_vboID;
	GLuint m_iboID;
	GLuint m_textureID;

	size_t m_indexCount;
public:
	Mesh(const vector<Vertex>& vertices, const vector<GLuint>& indices, GLuint textureID) : m_textureID(textureID) ,m_indexCount(indices.size()) {
		glGenVertexArrays(1, &m_vaoID);
		glGenBuffers(1, &m_vboID);
		glGenBuffers(1, &m_iboID);
		
		glBindVertexArray(m_vaoID);

		glBindBuffer(GL_ARRAY_BUFFER, m_vboID);
		glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), vertices.data(), GL_STATIC_DRAW);

		glEnableVertexAttribArray(0);
		glEnableVertexAttribArray(1);
		glEnableVertexAttribArray(2);
		glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, Position));
		glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, TexCoord));
		glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, Normal));

		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_iboID);
		glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(GLuint), indices.data(), GL_STATIC_DRAW);
	}

	~Mesh() {
		glDeleteBuffers(1, &m_vboID);
		glDeleteBuffers(1, &m_iboID);
		glDeleteVertexArrays(1, &m_vaoID);
	}

	void Draw() {
		glBindVertexArray(m_vaoID);
		SelectResource(m_textureID);
		glDrawElements(GL_TRIANGLES, m_indexCount, GL_UNSIGNED_INT, nullptr);
	}

	void DrawWire() {
		glBindVertexArray(m_vaoID);
		SelectResource(-1);
		glDrawElements(GL_LINES, m_indexCount, GL_UNSIGNED_INT, nullptr);
	}
};

class MeshInstanced {
private:
	GLuint m_vaoID;
	GLuint m_vboID;
	GLuint m_iboID;
	GLuint m_ivboID;
	GLuint m_textureID;

	size_t m_indexCount;
	size_t m_instanceCount;
public:
	MeshInstanced(const vector<Vertex>& vertices, const vector<GLuint>& indices, GLuint textureID, const vector<vec3>& instancePos) : m_textureID(textureID), m_indexCount(indices.size()), m_instanceCount(instancePos.size()) {
		glGenVertexArrays(1, &m_vaoID);
		glBindVertexArray(m_vaoID);
		
		glGenBuffers(1, &m_vboID);
		glBindBuffer(GL_ARRAY_BUFFER, m_vboID);
		glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), vertices.data(), GL_STATIC_DRAW);
		glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, Position));
		glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, TexCoord));
		glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, Normal));
		glEnableVertexAttribArray(0);
		glEnableVertexAttribArray(1);
		glEnableVertexAttribArray(2);

		glGenBuffers(1, &m_iboID);
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_iboID);
		glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(GLuint), indices.data(), GL_STATIC_DRAW);
		
		glGenBuffers(1, &m_ivboID);
		glBindBuffer(GL_ARRAY_BUFFER, m_ivboID);
		glBufferData(GL_ARRAY_BUFFER, instancePos.size() * sizeof(vec3), instancePos.data(), GL_STATIC_DRAW);
		glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, sizeof(vec3), (void*)0);
		glEnableVertexAttribArray(3);
		glVertexAttribDivisor(3, 1);

	}

	~MeshInstanced() {
		glDeleteBuffers(1, &m_vboID);
		glDeleteBuffers(1, &m_ivboID);
		glDeleteBuffers(1, &m_iboID);
		glDeleteVertexArrays(1, &m_vaoID);
	}

	void UpdateAll(const vector<vec3>& instancePos) {
		m_instanceCount = instancePos.size();
		glBindVertexArray(m_vaoID);
		glBindBuffer(GL_ARRAY_BUFFER, m_ivboID);
		glBufferData(GL_ARRAY_BUFFER, instancePos.size() * sizeof(vec3), instancePos.data(), GL_STATIC_DRAW);
		glBindBuffer(GL_ARRAY_BUFFER, 0);
	}

	void Draw() {
		glBindVertexArray(m_vaoID);
		SelectResource(m_textureID);
		glDrawElementsInstanced(GL_TRIANGLES, m_indexCount, GL_UNSIGNED_INT, nullptr, m_instanceCount);
	}

	void DrawWire() {
		glBindVertexArray(m_vaoID);
		SelectResource(-1);
		glDrawElementsInstanced(GL_LINES, m_indexCount, GL_UNSIGNED_INT, nullptr, m_instanceCount);
	}
};