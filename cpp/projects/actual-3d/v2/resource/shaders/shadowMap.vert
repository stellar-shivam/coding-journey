#version 330 core
layout (location = 0) in vec3 aPos;
layout(location = 1) in vec2 a_texCoord;
layout(location = 3) in vec3 offset;

uniform mat4 lightProjection;

varying vec2 v_texCoord;
//uniform mat4 model;

void main(){
	vec3 w_pos = aPos + offset;
	v_texCoord = a_texCoord;
	gl_Position = lightProjection * vec4(w_pos, 1.0);
}
