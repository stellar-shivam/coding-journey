#ifndef SHARED_SHADER_RESOURCE_GLSL
#define SHARED_SHADER_RESOURCE_GLSL
#include "light.glsl"
#include "ray.glsl"
#include "rayTraversalBrickmap.glsl"

//UNIFORMS
uniform float aspectRatio = 1, fov = 1.5;
uniform vec3 cam, camrot;

//FUNCTIONS
void InitializeRay(out Ray ray, vec2 coord){
		float degreeToRadian  = 1.0/57.2957795;
		float sinrotH   = sin(camrot.x* degreeToRadian );
		float cosrotH   = cos(camrot.x* degreeToRadian );
		float sinrotV   = sin(camrot.y* degreeToRadian );
		float cosrotV   = cos(camrot.y* degreeToRadian );
		float sinrotH90 = sin((camrot.x+90.0)* degreeToRadian );
		float cosrotH90 = cos((camrot.x+90.0)* degreeToRadian );
		float sinrotV90 = sin((camrot.y+90.0)* degreeToRadian );
		float cosrotV90 = cos((camrot.y+90.0)* degreeToRadian );
		float srhMcrv   = sinrotH * cosrotV;
		float crv90Msrh = cosrotV90 * sinrotH;
		float crhMcrv   = cosrotH * cosrotV;
		float crv90Mcrh = cosrotV90 * cosrotH;
		float u   		= coord.x*fov;
		float v   		= coord.y*aspectRatio*fov;
		
		ray.pos = cam;
		ray.dir = vec3( srhMcrv + sinrotH90 * u + crv90Msrh * v,
					 sinrotV + sinrotV90 * v,
					 crhMcrv + cosrotH90 * u + crv90Mcrh * v);
		ray.dir /= fov;
		ray.dir = normalize(ray.dir);
}
#endif