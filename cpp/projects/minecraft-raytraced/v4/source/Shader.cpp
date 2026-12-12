#include "Shader.hpp"
#include <iostream>
#include <sstream>
#include <vector>
#include <fstream>
#include <glm/gtc/type_ptr.hpp>

bool sharedResourceBind = false;
std::vector <GLuint> AllGLPrograms;
std::unordered_map<std::string, GLint> SharedResource::SharedUniformLocationCache;

std::string readFile(const std::string& filePath) {
	std::ifstream file(filePath);
	std::stringstream buffer;
	buffer << file.rdbuf();
	return buffer.str();
}

std::string preprocessShader(const std::string& shaderCode, const std::string& directory) {
	std::istringstream stream(shaderCode);
	std::string line;
	std::string processedCode;

	while (std::getline(stream, line)) {
		if (line.find("#include") != std::string::npos) {
			std::string includeFile = line.substr(line.find("\"") + 1);
			includeFile = includeFile.substr(0, includeFile.find("\""));
			std::string includeCode = readFile(directory + "/" + includeFile);
			processedCode += preprocessShader(includeCode, directory);
		}
		else {
			processedCode += line + "\n";
		}
	}

	return processedCode;
}

//Rendering Shader
void Shader::CheckProgramError(GLuint errorType, const std::string& message){
	GLint status = 0;
	GLchar error[1024] = { 0 };

	glGetProgramiv(m_programID, errorType, &status);

	if (status == GL_FALSE) {
		glGetProgramInfoLog(m_programID, sizeof(error), nullptr, error);
		std::cout << message << ": '" << error << "'" << std::endl;
	}
}

void Shader::CheckShaderError(GLuint shader, GLuint errorType, const std::string& message){
	GLint status = 0;
	GLchar error[1024] = { 0 };

	glGetShaderiv(shader, errorType, &status);

	if (status == GL_FALSE) {
		glGetShaderInfoLog(shader, sizeof(error), nullptr, error);
		std::cout << message << ": '" << error << "'" << std::endl;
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
		std::cout << "Failed to allocate memory for shader." << std::endl;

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

	std::string vertexCode = readFile("./resource/shaders/" + vertexShaderFileName);
	std::string fragmentCode = readFile("./resource/shaders/" + fragmentShaderFileName);

	std::string preprocessedVertexCode = preprocessShader(vertexCode, "./resource/shaders");
	std::string preprocessedFragmentCode = preprocessShader(fragmentCode, "./resource/shaders");

	return std::make_shared<Shader>(preprocessedVertexCode, preprocessedFragmentCode);
}

std::shared_ptr<Shader> Shader::Load(const std::string& computeShaderFileName)
{
	std::string computeCode = readFile("./resource/shaders/" + computeShaderFileName);

	std::string preprocessedComputeCode = preprocessShader(computeCode, "./resource/shaders");

	return std::make_shared<Shader>(preprocessedComputeCode);
}


Shader::Shader(const std::string& vertexShaderText,
			   const std::string& fragmentShaderText)
{
	m_programID = glCreateProgram();
	AllGLPrograms.push_back(m_programID);
	AddShader(vertexShaderText, GL_VERTEX_SHADER);
	AddShader(fragmentShaderText, GL_FRAGMENT_SHADER);
	Compile();
}

Shader::Shader(const std::string& computeShaderText)
{
	m_programID = glCreateProgram();
	AllGLPrograms.push_back(m_programID);
	AddShader(computeShaderText, GL_COMPUTE_SHADER);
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
	if (sharedResourceBind) {
		glUseProgram(m_programID);
		sharedResourceBind = false;
	}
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

void Shader::SetUniformV2(const std::string& name, const vec2 value) {
	GLint location = GetUniformLocation(name);
	glUniform2f(location, value.x, value.y);
}

void Shader::SetUniform(const std::string& name, const vec3 value) {
	GLint location = GetUniformLocation(name);
	glUniform3f(location, value.x, value.y, value.z);
}

void Shader::SetUniformV2(const std::string& name, const float value[2]) {
	GLint location = GetUniformLocation(name);
	glUniform2f(location, value[0], value[1]);
}

void Shader::SetUniform(const std::string& name, const float value[3]) {
	GLint location = GetUniformLocation(name);
	glUniform3f(location, value[0], value[1], value[2]);
}


//Shared Resources
GLint SharedResource::GetUniformLocation(const std::string& name, GLuint programID) {
	std::string nameG = name + std::to_string(programID);
	if (SharedUniformLocationCache.find(nameG) != SharedUniformLocationCache.end())
		return SharedUniformLocationCache[nameG];

	GLint location = glGetUniformLocation(programID, name.c_str());
	SharedUniformLocationCache[nameG] = location;

	sharedResourceBind = true;
	return location;
}

void SharedResource::SetUniform(const std::string& name, const GLint value) {
	for (int i = 0; i < AllGLPrograms.size(); ++i) {
		glUseProgram(AllGLPrograms[i]);
		GLint location = GetUniformLocation(name, AllGLPrograms[i]);
		glUniform1i(location, value);
	}
}

void SharedResource::SetUniform(const std::string& name, const std::vector<GLint> value) {
	for (int i = 0; i < AllGLPrograms.size(); ++i) {
		glUseProgram(AllGLPrograms[i]);
		GLint location = GetUniformLocation(name, AllGLPrograms[i]);
		glUniform1iv(location, value.size(), value.data());
	}
}
void SharedResource::SetUniform(const std::string& name, const GLfloat value) {
	for (int i = 0; i < AllGLPrograms.size(); ++i) {
		glUseProgram(AllGLPrograms[i]);
		GLint location = GetUniformLocation(name, AllGLPrograms[i]);
		glUniform1f(location, value);
	}
}
void SharedResource::SetUniform(const std::string& name, const std::vector<GLfloat> value) {
	for (int i = 0; i < AllGLPrograms.size(); ++i) {
		glUseProgram(AllGLPrograms[i]);
		GLint location = GetUniformLocation(name, AllGLPrograms[i]);
		glUniform1fv(location, value.size(), value.data());
	}
}
void SharedResource::SetUniformV2(const std::string& name, const vec2 value) {
	for (int i = 0; i < AllGLPrograms.size(); ++i) {
		glUseProgram(AllGLPrograms[i]);
		GLint location = GetUniformLocation(name, AllGLPrograms[i]);
		glUniform2f(location, value.x, value.y);
	}
}
void SharedResource::SetUniform(const std::string& name, const vec3 value) {
	for (int i = 0; i < AllGLPrograms.size(); ++i) {
		glUseProgram(AllGLPrograms[i]);
		GLint location = GetUniformLocation(name, AllGLPrograms[i]);
		glUniform3f(location, value.x, value.y, value.z);
	}
}

void SharedResource::SetUniformV2(const std::string& name, const float value[2]) {
	for (int i = 0; i < AllGLPrograms.size(); ++i) {
		glUseProgram(AllGLPrograms[i]);
		GLint location = GetUniformLocation(name, AllGLPrograms[i]);
		glUniform2f(location, value[0], value[1]);
	}
}

void SharedResource::SetUniform(const std::string& name, const float value[3]) {
	for (int i = 0; i < AllGLPrograms.size(); ++i) {
		glUseProgram(AllGLPrograms[i]);
		GLint location = GetUniformLocation(name, AllGLPrograms[i]);
		glUniform3f(location, value[0], value[1], value[2]);
	}
}