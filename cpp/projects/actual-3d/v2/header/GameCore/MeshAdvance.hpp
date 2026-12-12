#pragma once
#include <GL/glew.h>
#include <glm/glm.hpp>
#include <vector>
#include "GameCore/Shader.hpp"
#define vec2 glm::vec2
#define ivec3 glm::ivec3
#define vec3 glm::vec3
using namespace std;

void SelectMesh(int id);

struct Vertex
{
	Vertex(const vec3& position, const vec2& texCoord, const vec3& normal) :
		Position(position), TexCoord(texCoord), Normal(normal) {}

	vec3 Position;
	vec2 TexCoord;
	vec3 Normal;
};

struct VertexUI
{
	VertexUI(const vec3& position, const vec2& texCoord) :
		Position(position), TexCoord(texCoord) {}

	vec3 Position;
	vec2 TexCoord;
};

struct MeshUI {
	GLuint VAO, VBO;
	vector<VertexUI> vertices;

	MeshUI() = default;

	void CreateMesh() {
		glGenVertexArrays(1, &VAO);
		glBindVertexArray(VAO);

		glGenBuffers(1, &VBO);
		glBindBuffer(GL_ARRAY_BUFFER, VBO);
		glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(VertexUI), vertices.data(), GL_STATIC_DRAW);

		glEnableVertexAttribArray(0);
		glEnableVertexAttribArray(1);
		glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(VertexUI), (void*)offsetof(VertexUI, Position));
		glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(VertexUI), (void*)offsetof(VertexUI, TexCoord));
	}

	~MeshUI() {
		glDeleteBuffers(1, &VBO);
		glDeleteVertexArrays(1, &VAO);
	}

	void Draw() {
		glBindVertexArray(VAO);
		glDrawArrays(GL_TRIANGLES, 0, vertices.size());
	}
};

class Mesh {
private:
public:
	GLuint VAO, VBO, IBO, meshID;
	vector<Vertex> vertices;
	vector<GLuint> indices;

	size_t m_indicesCount = 0;

	Mesh() = default;

	void CreateMesh(GLuint textureID){
		meshID = textureID;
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
		glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(GLuint), indices.data(), GL_DYNAMIC_DRAW);
		m_indicesCount = indices.size();
	}

	~Mesh() {
		glDeleteBuffers(1, &VBO);
		glDeleteBuffers(1, &IBO);
		glDeleteVertexArrays(1, &VAO);
	}

	void Unlock() {
		vertices.clear();
		indices.clear();
	}

	inline void Lock() {
		Update();
	}

	void Update() {
		glBindVertexArray(VAO);
		
		glBindBuffer(GL_ARRAY_BUFFER, VBO);
		glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), vertices.data(), GL_STATIC_DRAW);
		
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, IBO);
		glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(GLuint), indices.data(), GL_DYNAMIC_DRAW);
		m_indicesCount = indices.size();
	}

	void Draw() {
		glBindVertexArray(VAO);
		SelectMesh(meshID);
		glDrawElements(GL_TRIANGLES, m_indicesCount, GL_UNSIGNED_INT, nullptr);
	}

	void DrawWire() {
		glBindVertexArray(VAO);
		SelectMesh(-1);
		glDrawElements(GL_LINES, m_indicesCount, GL_UNSIGNED_INT, nullptr);
	}
};

class MeshInstanced {
private:
public:
	GLuint VAO, VBO, IBO, meshID;
	GLuint instanceVBO;
	vector<Vertex> vertices;
	vector<GLuint> indices;
	vector<vec3> instancePos;

	size_t m_indicesCount;
	size_t m_instanceCount;

	MeshInstanced() = default;

	void CreateMesh(GLuint textureID) {
		meshID = textureID;
		
		//VAO
		glGenVertexArrays(1, &VAO);
		glBindVertexArray(VAO);

		//VBO
		glGenBuffers(1, &VBO);
		glBindBuffer(GL_ARRAY_BUFFER, VBO);
		glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), vertices.data(), GL_STATIC_DRAW);

		glEnableVertexAttribArray(0);
		glEnableVertexAttribArray(1);
		glEnableVertexAttribArray(2);
		glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, Position));
		glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, TexCoord));
		glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, Normal));

		//Indices IBO
		glGenBuffers(1, &IBO);
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, IBO);
		glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(GLuint), indices.data(), GL_STATIC_DRAW);
		m_indicesCount = indices.size();

		//InstanceVBO
		glGenBuffers(1, &instanceVBO);
		glBindBuffer(GL_ARRAY_BUFFER, instanceVBO);
		glBufferData(GL_ARRAY_BUFFER, instancePos.size() * sizeof(vec3), instancePos.data(), GL_DYNAMIC_DRAW);

		glEnableVertexAttribArray(3);
		glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, sizeof(vec3), (void*)0);
		glVertexAttribDivisor(3, 1);
		m_instanceCount = instancePos.size();
	}

	~MeshInstanced() {
		glDeleteBuffers(1, &VBO);
		glDeleteBuffers(1, &instanceVBO);
		glDeleteBuffers(1, &IBO);
		glDeleteVertexArrays(1, &VAO);
	}

	void Update() {
		m_instanceCount = instancePos.size();
		glBindVertexArray(VAO);
		glBindBuffer(GL_ARRAY_BUFFER, instanceVBO);
		glBufferData(GL_ARRAY_BUFFER, instancePos.size() * sizeof(vec3), instancePos.data(), GL_DYNAMIC_DRAW);
	}

	void Draw() {
		glBindVertexArray(VAO);
		SelectMesh(meshID);
		glDrawElementsInstanced(GL_TRIANGLES, m_indicesCount, GL_UNSIGNED_INT, nullptr, m_instanceCount);
	}

	void DrawWire() {
		glBindVertexArray(VAO);
		SelectMesh(-1);
		glDrawElementsInstanced(GL_LINES, m_indicesCount, GL_UNSIGNED_INT, nullptr, m_instanceCount);
	}
};

struct MeshInstancedSystem {
	vector <MeshInstanced> mesh;

	void Unlock() {
		for(auto &currentMesh : mesh)
			currentMesh.instancePos.clear();
	}

	void Lock() {
		for (auto& currentMesh : mesh)
			currentMesh.Update();
	}

	void Render() {
		for (auto& currentMesh : mesh)
			currentMesh.Draw();
	}
};