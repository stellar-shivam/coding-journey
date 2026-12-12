#version 430

layout(location = 0) in vec3 a_position;

varying vec2 u_pos;

void main()
{
	gl_Position = vec4(a_position, 1.0);
	//u_pos = (a_position.xy + 1.0)*0.5; // (0 - 1) Range
	u_pos = a_position.xy*0.5; // (-0.5 - 0.5) Range
}