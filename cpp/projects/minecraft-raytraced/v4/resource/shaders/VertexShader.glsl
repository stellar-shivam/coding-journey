#version 430

layout(location = 0) in vec3 a_position;

varying vec2 pos;

void main()
{
	gl_Position = vec4(a_position, 1.0);
	pos = a_position.xy * 0.5;
}