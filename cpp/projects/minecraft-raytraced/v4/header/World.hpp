#pragma once
#include <glm/glm.hpp>
#include <SDL2/SDL.h>
#include <time.h>
#include "Shader.hpp"
#include "PerlinNoise.hpp"
#define vec2 glm::vec2
#define ivec3 glm::ivec3
#define vec3 glm::vec3
using namespace std;

class World {
public:
	ivec3 size = ivec3(1);
	vec3 centre = ivec3(0.5);
	float* data;
	int seaLevel = 0, snowLevel = 0, maxHeight = 0, shaderDataChannels = 4, optimization = 0;
	float progress = 0.0f;
	shared_ptr<Shader> shader;
	GLuint gid = 0;
	bool readyForUpload = false, generated = false, optimized = false;
	bool programExit = false;
	float* heightMap;

	World(ivec3 nsize) : size(nsize)
	{
		seaLevel = size.y / 2 -1;
		snowLevel = (2 * size.y) / 3;
		heightMap = new float[size.x * size.z];
		centre = vec3(size) * 0.5f;
	}

	float RandomFast(float lower, float upper) {
		return (rand() / float(RAND_MAX)) * (upper - lower) + lower;
	}

	bool CheckBlockInRegin(int x, int y, int z, int area) {
		for (int k = z; k < z + area; ++k) {
			for (int j = y; j < y + area; ++j) {
				for (int i = x; i < x + area; ++i) {
					int index = (k * size.x * size.y + j * size.x + i) * shaderDataChannels;
					if (data[index + 3] == 0.0f) {
						return true;
					}
				}
			}
		}
		return false;
	}

	int CheckBlockRepetitionInRegin(int x, int y, int z, int area) {
		int index = (z * size.x * size.y + y * size.x + x) * shaderDataChannels;
		int baseValue = data[index]*255;
		for (int k = z; k < z + area; ++k) {
			for (int j = y; j < y + area; ++j) {
				for (int i = x; i < x + area; ++i) {
					index = (k * size.x * size.y + j * size.x + i) * shaderDataChannels;
					if (data[index]*255 != baseValue) {
						return 0;
					}
				}
			}
		}
		return baseValue;
	}

	void GenerateFlat() {
		delete[] data;
		data = new float[size.x * size.y * size.z * shaderDataChannels];
		cout << "World : Generation Flat Started" << endl;
		for (int z = 0; z < size.z; ++z) {
			progress = float(z + 1) / size.z;
			for (int y = 0; y < size.y; ++y) {
				for (int x = 0; x < size.x; ++x) {
					if (programExit) { return; }
					int index = (z * size.x * size.y + y * size.x + x) * shaderDataChannels;
					data[index] = 1 / 255.; // R
					data[index + 3] = 0 / 255.; // A
				}
			}
		}
		readyForUpload = true;
		progress = 0;
		cout << "World : Generation Completed" << endl;
	}

	int GetHeightAtPos(int x ,int z) {
		if (x > 0) x %= int(size.x);
		else x = (int(size.x) - (abs(x) % int(size.x))) - 1;
		if (z > 0) z %= int(size.z);
		else z = (int(size.z) - (abs(z) % int(size.z))) - 1;

		int height = heightMap[z * size.x + x] * size.y;
		if (height <= seaLevel)
			height = seaLevel;
		return height;
	}

	void GenerateHeightMap() {
		float* seedNoise = new float[size.x * size.z];

		const int octaves = 8;
		float bias = 1.2f;

		srand(SDL_GetTicks());
		for (int i = 0; i < size.x * size.z; ++i) {
			seedNoise[i] = RandomFast(0.0f, 1.0f);
		}

		for (int x = 0; x < size.x; ++x) {
			for (int z = 0; z < size.z; ++z) {
				float noise = 0.0f;
				float scale = 1.0f;
				float scaleAcc = 0.0f;
				for (int o = 0; o < octaves; ++o) {
					int pitch = size.x >> o;
					int SampleX1 = (x / pitch) * pitch;
					int SampleX2 = (SampleX1 + pitch) % size.x;
					int SampleZ1 = (z / pitch) * pitch;
					int SampleZ2 = (SampleZ1 + pitch) % size.x;
					float BlendX = (float)(x - SampleX1) / pitch;
					float BlendZ = (float)(z - SampleZ1) / pitch;
					float SampleT = (1.0f - BlendX) * seedNoise[SampleZ1 * size.x + SampleX1] + BlendX * seedNoise[SampleZ1 * size.x + SampleX2]; //dw
					float SampleB = (1.0f - BlendX) * seedNoise[SampleZ2 * size.x + SampleX1] + BlendX * seedNoise[SampleZ2 * size.x + SampleX2];

					noise += (BlendZ * (SampleB - SampleT) + SampleT) * scale;
					scaleAcc += scale;
					scale /= bias;
				}
				heightMap[z * size.x + x] = noise / scaleAcc;
			}
		}

		delete[] seedNoise;
	}



	void GenerateHeightMap2(vec2 offset) {
		int windowWidth = size.x;
		int windowHeight = size.z;
		const int GRID_SIZE = 256;
		for (int x = 0; x < windowWidth; x++)
		{
			for (int y = 0; y < windowHeight; y++)
			{
				int index = (y * windowWidth + x) ;


				float val = 0;

				float freq = 1;
				float amp = 1;

				for (int i = 0; i < 6; i++)
				{
					val += perlin((x + offset.x) * freq / GRID_SIZE, (y + offset.y) * freq / GRID_SIZE) * amp;

					freq *= 2;
					amp /= 2;

				}

				// Contrast
				val *= 1.2;

				// Clipping
				if (val > 1.0f)
					val = 1.0f;
				else if (val < -1.0f)
					val = -1.0f;

				val = (val +1) * 0.5;

				heightMap[index] = val;
			}
		}
	}

	void Generate(vec2 offset) {
		//Generate World
		delete[] data;
		cout << "World : Generation Started" << endl;
		data = new float[size.x * size.y * size.z * shaderDataChannels];
		
		//GenerateHeightMap2(offset);
		GenerateHeightMap2(vec2(0));

		for (int z = 0; z < size.z; ++z) {
			progress = float(z + 1)/size.z;
			for (int y = 0; y < size.y; ++y) {
				for (int x = 0; x < size.x; ++x) {
					if (programExit) { return; }
					int terrain_height = heightMap[z * size.x + x] * size.y;
					if (terrain_height > maxHeight) {
						maxHeight = terrain_height;
					}
					int index = (z * size.x * size.y + y * size.x + x) * shaderDataChannels;

					//data[index] = 0 / 255.; // R
					//data[index + 3] = 1 / 255.; // A

					if (y <= seaLevel) {//sea
						data[index] = 2 / 255.;//R
						data[index + 3] = 0; // A
						if (y < terrain_height) {
							data[index] = 4 / 255.;//R
							data[index + 3] = 0; // A
						}
					}
					else if (y < terrain_height) {//terrain
						if (snowLevel < y) {//snow
							data[index] = 3 / 255.;//R
							data[index + 3] = 0; // A
						}
						else if (seaLevel + 6 > y) {//sand
							data[index] = 4 / 255.;//R
							data[index + 3] = 0; // A
						}
						else {//grass
							data[index] = 1 / 255.;//R
							data[index + 3] = 0; // A
						}

					}//air
					else {
						data[index] = 0 / 255.; // R
						data[index + 3] = 1 / 255.; // A
					}
				}
			}
		}
		//delete[] heightMap;
		readyForUpload = true;
		progress = 0;
		cout << "World : Generation Completed" << endl;
	}

	void OptimizeBlock(int x, int y, int z, int area = 1)
	{
		area -= 1;
		int index = (z * size.x * size.y + y * size.x + x) * shaderDataChannels;
		int index2;
		if (area > 0) {
			for (int i = -area; i <= area; ++i) {
				for (int j = -area; j <= area; ++j) {
					for (int k = -area; k <= area; ++k) {
						if (!(i == 0 && j == 0 && k == 0)
							&& (x + i >= 0 && y + j >= 0 && z + k >= 0)
							&& (x + i < size.x && y + j < size.y && z + k < size.z))
						{
							index2 = ((z + k) * size.x * size.y + (y + j) * size.x + x + i) * shaderDataChannels;
							int dist2 = data[index2 + 3] * 255;
							int dist = max(abs(i), max(abs(j), abs(k)));
							if (dist2 > dist) {
								data[index2 + 3] = dist / 255.;
							}
						}
					}
				}
			}
		}
	}

	void Optimize() {
		if (optimization > 1) {
			for (int optimization_level = 2; optimization_level < optimization+1; optimization_level++) {
				cout << "World : Optimizing Level " << optimization_level << endl;
				//Initialize for Sign Distance
				for (int z = 0; z < size.z; ++z) {
					for (int y = seaLevel; y < size.y; ++y) {
						for (int x = 0; x < size.x; ++x) {
							int index = (z * size.x * size.y + y * size.x + x) * shaderDataChannels;
							if (data[index + 3] > 0.0f) { data[index + 3] = optimization_level / 255.; }
							//if (program_exit) { return; }
						}
					}
				}
			
				for (int z = 0; z < size.z; ++z) {
					progress = float(z + 1) / size.z;
					for (int y = seaLevel; y < maxHeight; ++y) {
						for (int x = 0; x < size.x; ++x) {
							if (programExit) { return; }
							int index = (z * size.x * size.y + y * size.x + x) * shaderDataChannels;
							if (data[index + 3] == 0.0f) { OptimizeBlock(x, y, z, optimization_level); }
						}
					}
				}
				readyForUpload = true;
				progress = 0;
				while (readyForUpload) {
					if (programExit) { return; }
					//wait
				}
			}
					
		}
	}

	void BindToShader(shared_ptr<Shader> shader) {
		cout << "World : Binded" << endl;
		shader->SetUniform("worldSize", size);
		glGenTextures(1, &gid);
		glBindTexture(GL_TEXTURE_3D, gid);
		glTexImage3D(GL_TEXTURE_3D, 0, GL_RGBA8, size.x, size.y, size.z, 0, GL_RGBA, GL_FLOAT, data);
		glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
		glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	}

	void Update() {
		if (readyForUpload) {
			cout << "World : Updated" << endl;
			Upload();
			readyForUpload = false;
		}
	}

	void Upload() {
		glTexSubImage3D(GL_TEXTURE_3D, 0, 0, 0, 0, size.x, size.y, size.z, GL_RGBA, GL_FLOAT, data);
	}

	void Destroy() {
		delete[] data;
	}
};