#pragma once
#include <glm/glm.hpp>
#include <iostream>
#include <vector>
#include "Shader.hpp"
#include "World.hpp"
#define vec2 glm::vec2
#define ivec2 glm::ivec2
#define ivec3 glm::ivec3
#define vec3 glm::vec3
using namespace std;

class Brick {
public:
	int fill;
	int locationIndex;
	int allBlock;
};

class Brickmap {
public:
	int blockPerBrick = 8;
	ivec3 size = ivec3(1);
	Brick* bricks;
	int* data;
	shared_ptr<Shader> shader;
	GLuint dataGid = 0, mapGid = 0;
	bool readyForUpload = false;
	bool programExit = false;
	World* world;
	int dataSize = 0;

	Brickmap(World* nworld, int nblockPerBrick) : blockPerBrick(nblockPerBrick)
	{
		world = nworld;
		size = world->size;
		size /= blockPerBrick;
	}

	void Generate() {
		bricks = new Brick[size.x * size.y * size.z];
		data = new int[world->size.x * world->size.y * world->size.z];
		for (int i = 0; i < size.x * size.y * size.z; ++i) {
			bricks[i].fill = 0;
			bricks[i].locationIndex = 0;
		}

		for (int i = 0; i < world->size.x * world->size.y * world->size.z; ++i) {
			data[i] = 0;
		}
		dataSize = 0;
		cout << "Brickmap : Generation Started" << endl;
		for (int z = 0; z < size.z; ++z) {
			for (int y = 0; y < size.y; ++y) {
				for (int x = 0; x < size.x; ++x) {
					if (programExit) { return; }
					int index = z * size.y * size.x + y * size.x + x;
					bricks[index] = Brick(1 - world->CheckBlockInRegin(x * blockPerBrick, y * blockPerBrick, z * blockPerBrick, blockPerBrick), 0);
					if (bricks[index].fill == 0) {
						bricks[index].locationIndex = dataSize;
						bricks[index].allBlock = world->CheckBlockRepetitionInRegin(x * blockPerBrick, y * blockPerBrick, z * blockPerBrick, blockPerBrick);
						//bricks[index].allBlock = 0;
						if (bricks[index].allBlock == 0) {
							//fill data
							for (int k = 0; k < blockPerBrick; ++k) {
								for (int j = 0; j < blockPerBrick; ++j) {
									for (int i = 0; i < blockPerBrick; ++i) {
										int worldIndex = ((x * blockPerBrick + i) + (y * blockPerBrick + j) * world->size.x + (z * blockPerBrick + k) * world->size.x * world->size.y) * world->shaderDataChannels;
										int value = int(world->data[worldIndex] * 255);
										data[dataSize] = value;
										++dataSize;
									}
								}
							}
						}

					}
				}
			}
		}
		world->Destroy();
		readyForUpload = true;
		cout << "Brickmap : Generation Completed" << endl;
	}

	void OptimizeBrick(int x, int y, int z, int area = 1)
	{
		area -= 1;
		int index = (z * size.x * size.y + y * size.x + x);
		int index2;
		if (area > 0) {
			for (int i = -area; i <= area; ++i) {
				for (int j = -area; j <= area; ++j) {
					for (int k = -area; k <= area; ++k) {
						if (!(i == 0 && j == 0 && k == 0)
							&& (x + i >= 0 && y + j >= 0 && z + k >= 0)
							&& (x + i < size.x && y + j < size.y && z + k < size.z))
						{
							index2 = ((z + k) * size.x * size.y + (y + j) * size.x + x + i);
							int dist2 = bricks[index2].fill;
							int dist = max(abs(i), max(abs(j), abs(k)));
							if (dist2 > dist) {
								bricks[index2].fill = dist;
							}
						}
					}
				}
			}
		}
	}

	void Optimize(int optimization) {
		optimization++;
		if (optimization > 1) {
			for (int optimization_level = 2; optimization_level < optimization + 1; optimization_level++) {
				cout << "Brickmap : Optimizing Level " << optimization_level << endl;
				//Initialize for Sign Distance
				for (int z = 0; z < size.z; ++z) {
					for (int y = 0; y < size.y; ++y) {
						for (int x = 0; x < size.x; ++x) {
							int index = (z * size.x * size.y + y * size.x + x);
							if (bricks[index].fill > 0) { bricks[index].fill = optimization_level; }
							//if (program_exit) { return; }
						}
					}
				}

				for (int z = 0; z < size.z; ++z) {
					for (int y = 0; y < size.y; ++y) {
						for (int x = 0; x < size.x; ++x) {
							if (programExit) { return; }
							int index = (z * size.x * size.y + y * size.x + x);
							if (bricks[index].fill == 0.0f) { OptimizeBrick(x, y, z, optimization_level); }
						}
					}
				}
				readyForUpload = true;
				while (readyForUpload) {
					if (programExit) { return; }
					//wait
				}
			}

		}
	}

	void BindToShader(shared_ptr<Shader> shader) {
		cout << "Brickmap : Binded" << endl;
		shader->SetUniform("brickmapSize", size);
		shader->SetUniform("brickmapBlockPerBrick", blockPerBrick);
	}

	void GenerateData() {
		glGenBuffers(1, &mapGid);
		glBindBuffer(GL_SHADER_STORAGE_BUFFER, mapGid);
		glBufferData(GL_SHADER_STORAGE_BUFFER, size.x * size.y * size.z*sizeof(Brick), nullptr, GL_DYNAMIC_COPY);
		glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, mapGid); // Binding point 0

		glGenBuffers(1, &dataGid);
		glBindBuffer(GL_SHADER_STORAGE_BUFFER, dataGid);
		glBufferData(GL_SHADER_STORAGE_BUFFER, 0, nullptr, GL_DYNAMIC_COPY);
		glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 1, dataGid); // Binding point 1

		glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0); // Unbind
	}

	void Update() {
		if (readyForUpload) {
			cout << "Brickmap : Updated" << endl;
			static int mode = 2;
			Upload(mode);
			mode--;
			readyForUpload = false;
		}
	}

	void Upload(int mode) {
		glBindBuffer(GL_SHADER_STORAGE_BUFFER, mapGid);
		glBufferSubData(GL_SHADER_STORAGE_BUFFER, 0, size.x * size.y * size.z* sizeof(Brick), bricks);
		
		if(mode > 1)
		{
			GLuint newDataGid;
			glGenBuffers(1, &newDataGid);
			glBindBuffer(GL_SHADER_STORAGE_BUFFER, newDataGid);
			glBufferData(GL_SHADER_STORAGE_BUFFER, dataSize * sizeof(int), data, GL_DYNAMIC_COPY);
			glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 1, newDataGid);
			glDeleteBuffers(1, &dataGid);
			dataGid = newDataGid;
			cout << "Data Size : " << (dataSize * sizeof(int))/1000000.0 << " mb" << endl;
			delete[] data;
		}

		cout << "Bricks Size : " << (size.x * size.y * size.z * sizeof(Brick))/1000000.0 << " mb" << endl;

		//delete[] bricks;

		glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0); // Unbind the buffer
	}
};