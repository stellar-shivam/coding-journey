#version 330 core

varying vec2 v_texCoord;
varying vec3 v_normal;
varying float v_depth; 
uniform sampler2D u_texture0, u_texture1, u_texture2;
uniform vec3 sunDir;
uniform mat4 u_WVP;
uniform int SelectedResource;

void main(){
	vec3 col = vec3(0);
	if(SelectedResource == -2){ //lines
		col = vec3(1, 0, 0);
		gl_FragColor = vec4( col, 1);
		return;
	}
	else if(SelectedResource == -1){ //lines
		col = vec3(0);
		gl_FragColor = vec4( col, 1);
		return;
	}
	else if(SelectedResource == 0){ //landscape
		col = texture(u_texture0, v_texCoord).xyz;
	}
	else if (SelectedResource == 1){ //trees
		vec4 tcol = texture(u_texture1, v_texCoord);
		if(tcol.a < 0.9) discard;
		col = tcol.xyz;
	}
	else if (SelectedResource == 2){ //grass
		vec4 tcol = texture(u_texture2, v_texCoord);
		if(tcol.a < 0.9) discard;
		col = tcol.xyz;
	}
	else{ //default
		col = vec3(1,0,0);
	}


	vec3 normal = normalize(v_normal);
	//col = normal;
	vec3 lookdir = vec3(u_WVP[0][2], u_WVP[1][2], u_WVP[2][2]);
	vec3 specularReflectDir = normalize(reflect(-sunDir, normal));
	float specularStrength = max(0.0, dot(lookdir, specularReflectDir));
	float fresnel = pow((1 - dot(lookdir, normal)), 5);
	specularStrength = pow(specularStrength, 128.0) * fresnel * 2;
	float diffuse = dot(sunDir, normal);
	if(diffuse < 0) diffuse = 0;
	col = mix(col, vec3(1,1,1), specularStrength); 

	float fogStart = 200, fogEnd = 400;

	float fog = max((v_depth - fogStart)/(fogEnd - fogStart), 0);
	col = mix(col, vec3(1.0, 1.0, 1.0), fog);
	//col *= diffuse;
	gl_FragColor = vec4( col, 1);
	//gl_FragColor = vec4(diffuse);

	/*vec3 lighto = vec3(1000);
	vec3 lightDir = normalize(lighto - ray.pos);
	float diffuseStrength = max(0.0, dot(normal, lightDir));

	//Lighing = specular
	vec3 viewDir = normalize(cam - ray.pos);
	vec3 specularReflectDir = normalize(reflect(-lightDir, normal));
	float specularStrength = max(0.0, dot(viewDir, specularReflectDir));
	float fresnel = pow((1 - dot(viewDir, normal)), 5);
	specularStrength = pow(specularStrength, 128.0) * fresnel * 2;

	float light = diffuseStrength + specularStrength;*/
}