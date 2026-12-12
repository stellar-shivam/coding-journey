#version 430
uniform sampler2D ComputeShaderTexture;
varying vec2 pos;

//Main Function
void main()
{
	vec3 ComputeShaderTextureOutput = texture(ComputeShaderTexture, 0.5*(pos +1)).xyz; 
	gl_FragColor = vec4(ComputeShaderTextureOutput.r);
}