#version 430 core
#include "SharedShaderResource.glsl"

layout (local_size_x = 4, local_size_y = 4) in;

layout (rgba32f, binding = 0) uniform image2D img_output;


void main() {
    ivec2 pixel_coords = ivec2(gl_GlobalInvocationID.xy);
    vec2 uv = (vec2(pixel_coords) / vec2(imageSize(img_output))) * 2.0 - 1.0;
    uv.y *= aspectRatio;
    vec4 color = vec4(0.0);

    Ray ray;
	InitializeRay(ray, uv);
    PayLoad block;// = TraverseRay(ray, view + 10);
    color = vec4(block.d/view);
    //color = noise1(,)
	if( !block.collision ) { color = vec4(0); }

    imageStore(img_output, pixel_coords, color);
}