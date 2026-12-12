#version 430 core

#define TerrainId 0
#define TreeId 1
#define GrassId 2
#define WaterId 3

varying vec2 v_texCoord;
varying vec3 v_normal;
varying float v_depth; 
uniform float viewDist = 200; 
varying vec4 fragPosLight;
uniform sampler2D u_texture0, u_texture1, u_texture2, u_texture3, u_texture4;
layout(binding = 14) uniform sampler2D u_texture14;
uniform vec3 sunDir;
uniform vec3 fogCol;
uniform mat4 u_WVP;
uniform int MeshSelected;

void main(){

	//Albedo
	vec3 col = vec3(0);
	if(MeshSelected == -2){ //lines
		col = vec3(1, 0, 0);
		gl_FragColor = vec4( col, 1);
		return;
	}
	else if(MeshSelected == -1){ //lines
		col = vec3(0);
		gl_FragColor = vec4( col, 1);
		return;
	}
	else if(MeshSelected == TerrainId){
		col = texture(u_texture0, v_texCoord * 1024).xyz;
	}
	else if (MeshSelected == TreeId){
		vec4 tcol = texture(u_texture1, v_texCoord);
		if(tcol.a < 0.5) discard;
		col = tcol.xyz;
	}
	else if (MeshSelected == GrassId){
		vec4 tcol = texture(u_texture2, v_texCoord);
		if(tcol.a < 0.5) discard;
		col = tcol.xyz;
	}
	else if (MeshSelected == WaterId){
		col = texture(u_texture3, v_texCoord).xyz;
	}
	else{ //default
		col = vec3(0,1,1);
	}

	vec3 normal = v_normal;
	/*vec3 lookdir = vec3(u_WVP[0][2], u_WVP[1][2], u_WVP[2][2]);
	vec3 specularReflectDir = normalize(reflect(-sunDir, normal));
	float fresnel = pow((1 - dot(lookdir, normal)), 5);
	float specularStrength = max(0.0, dot(lookdir, specularReflectDir));
	specularStrength = pow(specularStrength, 128.0) * fresnel * 2;
	col = mix(col, vec3(1,1,1), clamp(specularStrength, 0, 1));*/

	//Lighting
	float ambient = 0.4;
	float diffuse = clamp(dot(sunDir, normal), 0, 1);
	float shadow = 0.0f;
	col *= diffuse * (1 - shadow) + ambient;

	float fogStart = viewDist * .75, fogEnd = viewDist;
	float fog = clamp((v_depth - fogStart)/(fogEnd - fogStart), 0, 1);
	col = mix(col, fogCol, fog);
	gl_FragColor = vec4( col, 1);
	return;
}

	/*vec3 lightCoords = (fragPosLight.xyz / fragPosLight.w);
	if(lightCoords.z <= 1)
	{
		lightCoords = (lightCoords + 1.0f) / 2.0f;
		//float closestDepth = texture(u_texture14, lightCoords.xy).r;
		float currentDepth = lightCoords.z;

		float bias = 0.002f;//max(0.025f * (1.0f - dot(normal, sunDir)), 0.0005f) ;
		
		int sampleRadius = 2;
		vec2 pixelSize = 1.0f / textureSize(u_texture14, 0);
		for (int y = -sampleRadius; y <= sampleRadius; y++)
		{
			for (int x = -sampleRadius; x <= sampleRadius; x++)
			{
				float closestDepth = texture(u_texture14, lightCoords.xy + vec2(x, y) * pixelSize).r;
				if(currentDepth > closestDepth + bias){
					shadow += 1.0f;
				}

			}
		}

		shadow /= (sampleRadius * 2 + 1) * (sampleRadius * 2 + 1);
	}*/