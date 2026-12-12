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
public:
	GLuint VAO, VBO, IBO, m_textureID;
	vector<Vertex> vertices;
	vector<GLuint> indices;

	size_t m_indexCount = 0;

	Mesh() = default;

	void CreateMesh(GLuint textureID){
		m_textureID = textureID;
		glGenVertexArrays(1, &VAO);
		glBindVertexArray(VAO);

		glGenBuffers(1, &VBO);
		glBindBuffer(GL_ARRAY_BUFFER, VBO);
		glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), vertices.data(), GL_STATIC_DRAW);

		glEnableVertexAttribArray(0);
		glEnableVertexAttribArray(1);
		glEnableVertexAttribArray(2);
		glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, Position));
		glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, TexCoord));
		glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, Normal));

		glGenBuffers(1, &IBO);
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, IBO);
		glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(GLuint), indices.data(), GL_STATIC_DRAW);
		m_indexCount = indices.size();
	}

	~Mesh() {
		glDeleteBuffers(1, &VBO);
		glDeleteBuffers(1, &IBO);
		glDeleteVertexArrays(1, &VAO);
	}

	void Draw() {
		glBindVertexArray(VAO);
		SelectResource(m_textureID);
		glDrawElements(GL_TRIANGLES, m_indexCount, GL_UNSIGNED_INT, nullptr);
	}

	void DrawWire() {
		glBindVertexArray(VAO);
		SelectResource(-1);
		glDrawElements(GL_LINES, m_indexCount, GL_UNSIGNED_INT, nullptr);
	}
};

class MeshInstanced {
private:
public:
	GLuint VAO, VBO, IBO, m_textureID;
	GLuint iVBO;
	vector<Vertex> vertices;
	vector<GLuint> indices;
	vector<vec3> instancePos;

	size_t m_indexCount;
	size_t m_instanceCount;
	MeshInstanced() = default;

	void CreateMesh(GLuint textureID) {
		m_textureID = textureID;
		glGenVertexArrays(1, &VAO);
		glBindVertexArray(VAO);

		glGenBuffers(1, &VBO);
		glBindBuffer(GL_ARRAY_BUFFER, VBO);
		glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), vertices.data(), GL_STATIC_DRAW);

		glEnableVertexAttribArray(0);
		glEnableVertexAttribArray(1);
		glEnableVertexAttribArray(2);
		glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, Position));
		glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, TexCoord));
		glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, Normal));

		glGenBuffers(1, &IBO);
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, IBO);
		glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(GLuint), indices.data(), GL_STATIC_DRAW);
		m_indexCount = indices.size();

		glGenBuffers(1, &iVBO);
		glBindBuffer(GL_ARRAY_BUFFER, iVBO);
		glBufferData(GL_ARRAY_BUFFER, instancePos.size() * sizeof(vec3), instancePos.data(), GL_DYNAMIC_DRAW);
		glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, sizeof(vec3), (void*)0);
		glEnableVertexAttribArray(3);
		glVertexAttribDivisor(3, 1);
		m_instanceCount = instancePos.size();
	}

	~MeshInstanced() {
		glDeleteBuffers(1, &VBO);
		glDeleteBuffers(1, &iVBO);
		glDeleteBuffers(1, &IBO);
		glDeleteVertexArrays(1, &VAO);
	}

	void Update() {
		//glBindVertexArray(VAO);
		m_instanceCount = instancePos.size();
		glBindBuffer(GL_ARRAY_BUFFER, iVBO);
		glBufferData(GL_ARRAY_BUFFER, instancePos.size() * sizeof(vec3), instancePos.data(), GL_DYNAMIC_DRAW);
		//glBindBuffer(GL_ARRAY_BUFFER, 0);
	}

	void Draw() {
		glBindVertexArray(VAO);
		SelectResource(m_textureID);
		glDrawElementsInstanced(GL_TRIANGLES, m_indexCount, GL_UNSIGNED_INT, nullptr, m_instanceCount);
	}

	void DrawWire() {
		glBindVertexArray(VAO);
		SelectResource(-1);
		glDrawElementsInstanced(GL_LINES, m_indexCount, GL_UNSIGNED_INT, nullptr, m_instanceCount);
	}
};