#include "GameCore/Shader.hpp"
#include <iostream>
#include <vector>
#include <fstream>
#include <GameCore/Macros.hpp>	
#include <GameCore/Utility.hpp>	
using namespace std;

//shader = Shader::Load("vertexShader.vert", "fragmentShader.frag");

void Shader::CheckProgramError(GLuint errorType, const std::string& message){
	GLint status = 0;
	GLchar error[1024] = { 0 };

	glGetProgramiv(m_programID, errorType, &status);

	if (status == GL_FALSE) {
		glGetProgramInfoLog(m_programID, sizeof(error), nullptr, error);
		LogConsole(message + ": '" + error + "'");
	}
}

void Shader::CheckShaderError(GLuint shader, GLuint errorType,
	const std::string& message){
	GLint status = 0;
	GLchar error[1024] = { 0 };

	glGetShaderiv(shader, errorType, &status);

	if (status == GL_FALSE) {
		glGetShaderInfoLog(shader, sizeof(error), nullptr, error);
		LogConsole(message + ": '" + error + "'");
	}
}

void Shader::Compile() {
	glLinkProgram(m_programID);
	CheckProgramError(GL_LINK_STATUS, "Failed to link program.");

	glValidateProgram(m_programID);
	CheckProgramError(GL_VALIDATE_STATUS, "Invalid program.");
}

void Shader::AddShader(const std::string& text, GLenum type) {
	GLuint shaderID = glCreateShader(type);

	if (shaderID == 0) 
		LogConsole("Failed to allocate memory for shader.");

	const GLchar* textChars[]{ text.c_str() };
	GLint textLengths[]{ text.length() };
	glShaderSource(shaderID, 1, textChars, textLengths);
	glCompileShader(shaderID);

	CheckShaderError(shaderID, GL_COMPILE_STATUS,
		"Failed to compile shader!");

	glAttachShader(m_programID, shaderID);
	m_shaders.push_back(shaderID);
}

std::shared_ptr<Shader> Shader::Load(const std::string& vertexShaderFileName, const std::string& fragmentShaderFileName)
{
	std::ifstream vsStream;
	vsStream.open("./resource/shaders/" + vertexShaderFileName);

	std::ifstream fsStream;
	fsStream.open("./resource/shaders/" + fragmentShaderFileName);

	std::string line;

	std::string vertexShaderText;
	while (std::getline(vsStream, line)) { vertexShaderText += line + "\n"; }

	std::string fragmentShaderText;
	while (std::getline(fsStream, line)) { fragmentShaderText += line + "\n"; }

	vsStream.close();
	fsStream.close();

	return std::make_shared<Shader>(vertexShaderText, fragmentShaderText);
}


Shader::Shader(const std::string& vertexShaderText,
			   const std::string& fragmentShaderText)
{
	m_programID = glCreateProgram();

	AddShader(vertexShaderText, GL_VERTEX_SHADER);
	AddShader(fragmentShaderText, GL_FRAGMENT_SHADER);

	Compile();
}

Shader::~Shader() {
	for (GLuint shaderID : m_shaders)
		glDeleteShader(shaderID);
	
	glDeleteProgram(m_programID);
}

void Shader::Bind() {
	glUseProgram(m_programID);
}

GLint  Shader::GetUniformLocation(const std::string& name) const {
	if (m_UniformLocationCache.find(name) != m_UniformLocationCache.end())
		return m_UniformLocationCache[name];

	GLint location = glGetUniformLocation(m_programID, name.c_str());
	m_UniformLocationCache[name] = location;
	return location;
}

//Uniforms----------------------------------------------------------------------------------\\

void Shader::SetUniform(const std::string& name, const GLint value) {
	GLint location = GetUniformLocation(name);
	glUniform1i(location, value);
}

void Shader::SetUniform(const std::string& name, const std::vector<GLint> value) {
	GLint location = GetUniformLocation(name);
	glUniform1iv(location, value.size(), value.data());
}

void Shader::SetUniform(const std::string& name, const GLfloat value) {
	GLint location = GetUniformLocation(name);
	glUniform1f(location, value);
}

void Shader::SetUniform(const std::string& name, const std::vector<GLfloat> value) {
	GLint location = GetUniformLocation(name);
	glUniform1fv(location, value.size(), value.data());
}

void Shader::SetUniform(const std::string& name, const vec3 value) {
	GLint location = GetUniformLocation(name);
	glUniform3f(location, value.x, value.y, value.z);
}

void Shader::SetUniform(const std::string& name, const mat4& value) {
	GLint location = GetUniformLocation(name);
	glUniformMatrix4fv(location, 1, GL_FALSE, glm::value_ptr(value));
}

//Texture-------------------------------------------------------------------\\
