#version 430
#include "SharedShaderResource.glsl"

//Private Variables
varying vec2 pos;
uniform int sm = 0;
uniform bool simple = true, outline = true, reflection = true;
uniform float u_time, u_timeskip, fog = 0.4, dayLength = 60, gamma = 1;
uniform vec3 skyColDay = vec3(0.4,0.7,0.9), skyColNight = vec3(0.0,0.0,0.1), lightColLate = vec3(1,1,1.0), lightColEarly = vec3(1.0,1.0,1.0);
uniform vec3 sunPos = vec3(1000);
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

vec3 GetBlockNormalOffset(int i, vec2 textureCoord, vec3 normal){
	vec3 normalOffset = vec3(0.5);
	if(i == 1) normalOffset = texture(textureData1, textureCoord).xyz;
	else if(i == 2) normalOffset = texture(textureData, textureCoord).xyz;
	else if(i == 4) normalOffset = texture(textureData2, textureCoord).xyz;
	else if(i == 3) normalOffset = texture(textureData3, textureCoord).xyz;
	normalOffset = (normalOffset -0.5)*2;
	normalOffset.z = 0;
	if(normal.y == -1 || normal.y == 1) { normalOffset = normalOffset.xzy;}
	else if(normal.x == -1 || normal.x == 1) { normalOffset = normalOffset.zxy;}
	if(i == 2) normalOffset *= 0.5;
	return normalOffset;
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
	//gl_FragColor = vec4(ComputeShaderTextureOutput, 1.0); 
	//if(debug == 5) return;
// 
	//cacheable
	float ambientStrength = ((sin(time/dayLength)+1)/2)*0.4;
	vec3 lightCol = mix(lightColLate, lightColEarly, (sin(time/dayLength*2)+1)/2);
	vec3 skyCol = mix(skyColNight, skyColDay , ambientStrength*2.5);
	//vec3 lighto = vec3(0, sin(time/dayLength)* arbSunDist, cos(time/dayLength)* arbSunDist);
	vec3 lighto = sunPos;

	/*vec2 coord = pos;
	float sphericalStrength = pow(length(coord.x),2) * sphericalAmplitude;
	coord.y += sphericalStrength;
	coord = Rotate(camrot.z) * coord;*/

	Ray ray;
	InitializeRay(ray, pos);
	ray.pos += ray.dir * (ComputeShaderTextureOutput.x * view - 2);

	//vec3 testCol = vec3(ray.dir.x, ray.dir.y, ray.dir.z);
	//gl_FragColor = vec4(testCol, 1);
	//return;

	//cacheable
	//Sun
	vec3 sunAngle = normalize(lighto - cam);
	float sunCos = max(dot(ray.dir, sunAngle), 0.0);
	float sunDist = length(lighto - cam);
	float sun = pow(sunCos, max(1.0, sunDist));
	float sunRay = pow(max(0.0, dot(ray.dir, sunAngle)), sunDist/20);
	
	//Blocks : By ray traversing
	PayLoad block;
	if(ComputeShaderTextureOutput.x < 1)
	block = TraverseRay(ray, view + 10);
	float depth = ComputeShaderTextureOutput.x + block.d/view; 
	

	/*if(debug == 1 || debug == 4){
		steps /= view;
		gl_FragColor = vec4(steps, steps , steps, 1.0); return;	
	}*/

	if( !block.collision )
	{	//Sky
		skyCol = mix(skyCol, lightCol , step(0, sun) * min(ambientStrength*2.5*sun*3 + sunRay,1.0));	
		gl_FragColor = vec4(skyCol, 1.0); return;
	}

	/*if(debug == 2){
		gl_FragColor = vec4(0.5 * (block.normal + 1), 1.0); return;	
	}*/

	sun = sun * step(sunDist, block.d);
	skyCol = mix(skyCol, lightCol , step(0, sun) * min(ambientStrength*2.5*sun*3 + sunRay,1.0));
	
	vec3 hitp = ray.pos + ray.dir * block.d;
	ray.pos += ray.dir * (block.d-0.001); 
	vec2 textureCoord = GetTexel(ray.pos, block.normal);
	if(block.i == 2){
		textureCoord.x += sin(time/4);
		textureCoord.y += cos(time/3);
	}

	if(!simple)
	block.normal += GetBlockNormalOffset(block.i, textureCoord, block.normal);

	//Fog
	float near = view * (1 - fog) ;
	float fogFactor = 1 - clamp((view - depth*view)/(view - near), 0.0, 1.0);

	//Albedo
	vec3 col = GetBlockCol(block.i);
	
	//if(simple){
		//if(length(textureCoord - 0.5) > 0.4) col = vec3(0);
		//if(block.i != 2 && outline && (abs(textureCoord.x - 0.5) > 0.41 || abs(textureCoord.y - 0.5) > 0.41)) col *= 0.5;
		//col = mix(col, skyCol ,fogFactor);//fog
		//gl_FragColor = vec4(col, 1.0);
		//return;
	//}

	//gl_FragColor = vec4(0);
	//return;


	//vec3 normal = normalize(calculateNormal(vec3(0,0.2,0.6))); 
	vec3 normal = normalize(block.normal);
	//cacheable
	vec3 reflectDir = reflect(ray.dir, normal);
    float eta = 1.0 / 1.33;
    vec3 refractedDir = refract(ray.dir, normal, eta);
	

	//cacheable 6
	//Lighting = diffuse 
	vec3 lightDir = normalize(lighto - ray.pos);
	float diffuseStrength = dot(normal, lightDir);
	if(diffuseStrength > 0) diffuseStrength *= 0.7;

	//Lighing = specular
	vec3 viewDir = normalize(cam - ray.pos);
	vec3 specularReflectDir = normalize(reflect(-lightDir, normal));
	float specularStrength = max(0.0, dot(viewDir, specularReflectDir));
	float fresnel = pow((1 - dot(viewDir, normal)), 2.5);
	specularStrength = pow(specularStrength, 128.0) * fresnel * 2;
	
	//Shadows
	ray.dir = lightDir;
	float ld = view;
	PayLoad lightCheck;
	if(ComputeShaderTextureOutput.g != 0 && !simple) lightCheck.collision = true;
	if(!simple && ComputeShaderTextureOutput.g != 0) lightCheck = TraverseRay(ray, ld);
	
	lightCheck.collision = false;
	if( lightCheck.collision){
		diffuseStrength *= 0.25;
		specularStrength = 0;
	}

	//SSR TODO
	//Reflections
	float rd = 0;
	if((block.i == 2 || block.i == 3) && reflection && !simple)
	{//water
		vec3 col2;
		if(block.i == 2){
			//Refract
			ray.dir = refractedDir;

			ignoreWater = true;
			PayLoad refractionCheck = TraverseRay(ray, 80);
			col = mix(col, vec3(0), refractionCheck.d/80);
			if(refractionCheck.collision){
				col2 = GetBlockCol(refractionCheck.i);
				float diffuseStrength2 = dot(refractionCheck.normal, lightDir);
				float light2 = diffuseStrength2;
				if(light2 > gamma) col2 = mix(col2, lightCol ,light2);//light
				else col2 = mix(col2, vec3(0), gamma - light2);//dark 
			}
			else{
				col2 = skyCol;
			}
			//float refractionStrength = 1 - refractionCheck.d/80;
			col = mix(col, col2, 0.15 );
		}


		ray.dir = reflectDir;
		float reflectionDist = 50;
		PayLoad reflectionCheck = TraverseRay(ray, reflectionDist);
		
		if(reflectionCheck.collision){
			col2 = GetBlockCol(reflectionCheck.i);
		}
		else{
			col2 = skyCol;
		}
		rd = reflectionCheck.d/reflectionDist;
		col = mix(col, col2, fresnel);
	}

	for(int i = 0; i < sm; ++i){
		TraverseRay(ray, view + 10);
		ray.pos.x += 100;
	}

	//Shade
	steps /= view;
	//float light = (diffuseStrength + ambientStrength + specularStrength * 2 - steps * 0.2) + sun*2;
	float light = diffuseStrength + specularStrength;
	//light = clamp(light, 0.0, 1.0);
	//col *= light;
	if(light > gamma) col = mix(col, lightCol ,light);//light
	else col = mix(col, vec3(0,0.06,0.1), (gamma - light)*0.4);//dark 
	
	//vec3 grayScale = vec3(col.x + col.y + col.z)/3;
	//col = mix(col, grayScale * skyCO, block.d/view);//fog
	
	//debug
	switch (debug){
		case 1:
			col = vec3(depth);
			break;
		case 2:
			col = (normal + 1) *0.5;
			break;
		case 3:
			//brickmap
			break;
		case 4:
			col = vec3(light);
			break;
		case 5:
			col = vec3(diffuseStrength, specularStrength, sun);
			break;
		case 6:
			col = vec3(0, lightCheck.d/ld, rd);
			break;
	}

	col = mix(col, max(skyCol, 0.0), fogFactor);//fog
	//skyCol = mix(skyCol, lightCol , step(0, sun) * min(ambientStrength*2.5*sun*3 + sunRay,1.0));
	gl_FragColor = vec4(col, 1.0);
}