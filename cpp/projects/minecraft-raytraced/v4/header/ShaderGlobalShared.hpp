#include <GL/glew.h>
#include <glm/glm.hpp>
#include <vector>
std::vector <GLuint> AllGLPrograms;
//RendererShader
//ComputeShader

void SetGlobalUniform(const std::string& name, const GLint value) {
	RendererShader->Bind();
	RendererShader->SetUniform(name, value);
	ComputeShader->Bind();
	ComputeShader->SetUniform(name, value);
}

void SetGlobalUniform(const std::string& name, const std::vector<GLint> value) {
	RendererShader->Bind();
	RendererShader->SetUniform(name, value);
	ComputeShader->Bind();
	ComputeShader->SetUniform(name, value);
}
void SetGlobalUniform(const std::string& name, const GLfloat value) {
	RendererShader->Bind();
	RendererShader->SetUniform(name, value);
	ComputeShader->Bind();
	ComputeShader->SetUniform(name, value);
}
void SetGlobalUniform(const std::string& name, const std::vector<GLfloat> value) {
	RendererShader->Bind();
	RendererShader->SetUniform(name, value);
	ComputeShader->Bind();
	ComputeShader->SetUniform(name, value);
}
void SetGlobalUniform(const std::string& name, const vec3 value) {
	RendererShader->Bind();
	RendererShader->SetUniform(name, value);
	ComputeShader->Bind();
	ComputeShader->SetUniform(name, value);
}
void SetGlobalUniformV2(const std::string& name, const vec2 value) {
	RendererShader->Bind();
	RendererShader->SetUniformV2(name, value);
	ComputeShader->Bind();
	ComputeShader->SetUniformV2(name, value);
}