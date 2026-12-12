#version 430
#include "SharedShaderResource.glsl"

//Private Variables
varying vec2 pos;
uniform int sm = 0;
uniform bool simple = true, outline = true, reflection = true;
uniform float u_time, u_timeskip, arbSunDist = 1000, fog = 0.4, dayLength = 60, gamma = 0.5;
uniform vec3 skyColDay = vec3(0.4,0.7,0.9), skyColNight = vec3(0.0,0.0,0.1), lightColLate = vec3(1,1,1.0), lightColEarly = vec3(1.0,1.0,1.0);
uniform sampler2D textureData, textureData1, textureData2, textureData3, ComputeShaderTexture;

const float time = u_time + u_timeskip;

vec2 GetTexel(vec3 pos, vec3 normal){
	vec3 hitCoord = pos - floor(pos);
	vec2 textureCoord = hitCoord.xz;
	if(normal.z == -1 || normal.z == 1){ textureCoord = hitCoord.xy; }
	else if(normal.y == -1 || normal.y == 1) { textureCoord = hitCoord.xz;}
	else if(normal.x == -1 || normal.x == 1) { textureCoord = hitCoord.yz;}
	return textureCoord;
}

vec3 GetBlockCol(int i){
	vec3 col;
	switch (i)
	{
	 case 0://air
		 col = vec3(0,0,0);
		 break;
	 case 1://grass
		 col = vec3(0,0.6,0);
		 break;
	 case 2://water
		 col = vec3(0,0.5,1)*0.5;
		 break;
	 case 3://ice
		 col = vec3(1,1,1);
		 break;
	 case 4://sand
		 col = vec3(1,1,0.6);
		 break;
	 default:
		 col = vec3(1,0,0);
		 break;
	 }
	 return col;
}

mat2 Rotate(float angle){
	return mat2(cos(angle), -sin(angle), sin(angle), cos(angle));
}

//Main Function
void main()
{
	vec3 ComputeShaderTextureOutput = texture(ComputeShaderTexture, 0.5*(pos +1)).xyz; 

	Ray ray;
	InitializeRay(ray, pos);
	ray.pos += ray.dir * (ComputeShaderTextureOutput.x * view - 2);
	
	//Blocks : By ray traversing
	PayLoad block;
	if(ComputeShaderTextureOutput.x > 0)
	block = TraverseRay(ray, view + 10);

	//if( !block.collision )
	//{	//Sky
		//gl_FragColor = vec4(skyColDay, 1.0); return;	
	//}

	ray.pos += ray.dir * (block.d-0.001); 
	vec2 textureCoord = GetTexel(ray.pos, block.normal);

	//Fog
	float near = view * (1 - fog) ;
	float fogFactor =  1 - clamp((view - (block.d+(ComputeShaderTextureOutput.r * view - 2)))/(view - near), 0.0, 1.0);

	//Albedo
	vec3 col = GetBlockCol(block.i);
	vec3 normal = normalize(block.normal);
	//cacheable
	vec3 reflectDir = reflect(ray.dir, normal);
    float eta = 1.0 / 1.33;
    vec3 refractedDir = refract(ray.dir, normal, eta);
	

	//cacheable 6
	//Lighting = diffuse 
	vec3 lighto = vec3(1000);
	vec3 lightDir = normalize(lighto - ray.pos);
	float diffuseStrength = max(0.0, dot(normal, lightDir));

	//Lighing = specular
	vec3 viewDir = normalize(cam - ray.pos);
	vec3 specularReflectDir = normalize(reflect(-lightDir, normal));
	float specularStrength = max(0.0, dot(viewDir, specularReflectDir));
	float fresnel = pow((1 - dot(viewDir, normal)), 5);
	specularStrength = pow(specularStrength, 128.0) * fresnel * 2;

	float light = diffuseStrength + specularStrength;
	col = mix(col, vec3(0), (1 - light)*gamma);//dark 	
	col = mix(col, skyColDay, fogFactor);//fog
	if(!block.collision)
	col = skyColDay;
	gl_FragColor = vec4(col, 1.0);
}