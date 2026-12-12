#pragma once

#include <string>
#include <memory>
#include <GL/glew.h>
#include <glm/glm.hpp>
#include <vector>
#include <unordered_map>
#define vec2 glm::vec2
#define ivec3 glm::ivec3
#define vec3 glm::vec3

extern std::vector <GLuint> AllGLPrograms;
extern bool sharedResourceBind;
std::string readFile(const std::string& filePath);
std::string preprocessShader(const std::string& shaderCode, const std::string& directory);

class Shader {
public:
	std::vector<GLuint> m_shaders;
	mutable std::unordered_map<std::string, GLint> m_UniformLocationCache;

	void CheckProgramError(GLuint errorType, const std::string& message);
	void CheckShaderError(GLuint shaderID, GLuint errorType, const std::string& message);
	void Compile();
	void AddShader(const std::string& text, GLenum type);
	GLint GetUniformLocation(const std::string& name) const;

public:
	GLuint m_programID;
	static std::shared_ptr<Shader> Load(const std::string& vertexShaderFileName, const std::string& fragmentShaderFileName);
	Shader(const std::string& vertexShaderText, const std::string& fragmentShaderText);
	static std::shared_ptr<Shader> Load(const std::string& computeShaderFileName);
	Shader(const std::string& computeShaderText);
	
	~Shader();
	void Bind();

	void SetUniform(const std::string& name, const GLint value);
	void SetUniform(const std::string& name, const std::vector<GLint> value);
	void SetUniform(const std::string& name, const GLfloat value);
	void SetUniform(const std::string& name, const std::vector<GLfloat> value);
	void SetUniform(const std::string& name, const vec3 value);
	void SetUniformV2(const std::string& name, const vec2 value);
	void SetUniform(const std::string& name, const float value[3]);
	void SetUniformV2(const std::string& name, const float value[2]);
};

namespace SharedResource {
	extern std::unordered_map<std::string, GLint> SharedUniformLocationCache;
	GLint GetUniformLocation(const std::string& name, GLuint programID);
	void SetUniform(const std::string& name, const GLint value);
	void SetUniform(const std::string& name, const std::vector<GLint> value);
	void SetUniform(const std::string& name, const GLfloat value);
	void SetUniform(const std::string& name, const std::vector<GLfloat> value);
	void SetUniformV2(const std::string& name, const vec2 value);
	void SetUniform(const std::string& name, const vec3 value);
	void SetUniform(const std::string& name, const float value[3]);
	void SetUniformV2(const std::string& name, const float value[2]);
}