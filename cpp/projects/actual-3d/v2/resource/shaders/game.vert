#version 430 core

#define TerrainId 0
#define TreeId 1
#define GrassId 2
#define WaterId 3

layout(location = 0) in vec3 a_position;
layout(location = 1) in vec2 a_texCoord;
layout(location = 2) in vec3 a_normal;
layout(location = 3) in vec3 offset;

uniform vec3 cam;
uniform float time;
uniform float animtime;
uniform int MeshSelected;
uniform mat4 u_WVP;
uniform mat4 lightProjection;

varying vec2 v_texCoord;
varying vec3 v_normal;
varying float v_depth;
varying vec4 fragPosLight;

void main()
{
		vec3 w_pos = a_position + offset;
		float strength = 0, speed = 0, offset = offset.x + offset.z;

		if (MeshSelected == TreeId){
			strength = 0.05;
			speed = 1;
		}
		else if (MeshSelected == GrassId){
			strength = 0.2;
			speed = 1.5;
		}

		w_pos.x += strength * sin(animtime * speed + offset) * a_position.y;
		w_pos.z += strength * cos(animtime * speed + offset) * a_position.y;

		v_texCoord = a_texCoord;
		v_normal = (a_normal);
		v_depth = length(w_pos - cam);
		fragPosLight = lightProjection * vec4(w_pos, 1.0f);
		gl_Position = u_WVP * vec4(w_pos, 1.0);
}