#pragma once

#include <string>
#include <memory>
#include <GL/glew.h>
#include <glm/glm.hpp>
#include <vector>
#include <unordered_map>
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <glm/gtc/type_ptr.hpp>
#define vec2 glm::vec2
#define ivec3 glm::ivec3
#define vec3 glm::vec3
#define mat4 glm::mat4

class Shader {
private:
	std::vector<GLuint> m_shaders;
	//int ImageCount = 0;
	mutable  std::unordered_map<std::string, GLint> m_UniformLocationCache;

	void CheckProgramError(GLuint errorType, const std::string& message);
	void CheckShaderError(GLuint shaderID, GLuint errorType, 
		const std::string& message);

	void Compile();
	void AddShader(const std::string& text, GLenum type);
	GLint  GetUniformLocation(const std::string& name) const;

public:
	GLuint m_programID;
	static std::shared_ptr<Shader> Load(const std::string& vertexShaderFileName, const std::string& fragmentShaderFileName);
	Shader(const std::string& vertexShaderText,
		   const std::string& fragmentShaderText);
	
	~Shader();
	void Bind();

	//GLuint LoadImg(string name, bool mipmap);
	//GLuint SurfImg(SDL_Surface* imgSurface, bool mipmap);
	void SetUniform(const std::string& name, const GLint value);
	void SetUniform(const std::string& name, const std::vector<GLint> value);
	void SetUniform(const std::string& name, const GLfloat value);
	void SetUniform(const std::string& name, const std::vector<GLfloat> value);
	void SetUniform(const std::string& name, const vec3 value);
	void SetUniform(const std::string& name, const mat4& value);
};

