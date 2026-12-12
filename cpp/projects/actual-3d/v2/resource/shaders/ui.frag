#version 430 core

layout(binding = 0) uniform sampler2D u_texture0;
layout(binding = 14) uniform sampler2D u_texture14;
layout(binding = 15) uniform sampler2D u_texture15;

varying vec2 v_texCoord;

void main(){
	vec2 uv = vec2(v_texCoord.x, v_texCoord.y);
	vec4 col = texture(u_texture15, uv);
	//vec4 col = vec4(texture(u_texture14, uv).r);
	if(col.a < 0.5) discard;
	gl_FragColor = vec4(col.xyz, 1);
}