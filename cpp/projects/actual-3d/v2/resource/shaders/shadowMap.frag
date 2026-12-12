#version 430 core

varying vec2 v_texCoord;
layout(binding = 1) uniform sampler2D u_texture1;
uniform int SelectedResource;
void main(){
	if (SelectedResource == 1){ //TreesMesh
		float d = texture(u_texture1, v_texCoord).a;
		if(d < 0.5) discard;
	}
}