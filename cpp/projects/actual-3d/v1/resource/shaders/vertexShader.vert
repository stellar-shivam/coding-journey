#version 330 core

layout(location = 0) in vec3 a_position;
layout(location = 1) in vec2 a_texCoord;
layout(location = 2) in vec3 a_normal;
layout(location = 3) in vec3 offset;

uniform vec3 cam;
varying vec2 v_texCoord;
varying vec3 v_normal;
varying float v_depth;
uniform float time;
uniform int SelectedResource;

uniform mat4 u_WVP;

void main()
{
	vec3 w_pos = a_position + offset;
	gl_Position = u_WVP * vec4(w_pos, 1.0);
	v_texCoord = a_texCoord;
	v_normal = (a_normal/255);
	v_depth = length(w_pos - cam);
}