#pragma once
#include <iostream>
#include <SDL2/SDL.h>
#include <GL/glew.h>
#include <SDL2/SDL_image.h>
#include <vector>

using namespace std;

class TextureManager {
private:
	vector<SDL_Surface*> surfaces;
	int width = 512, height = 512, layerCount = 1;
public:
	GLuint textureArrayID;

	void Init(int nwidth, int nheight)
	{
		if (!(IMG_Init(IMG_INIT_PNG) & IMG_INIT_PNG)) {
			std::cout << "IMG_Init Error: " << IMG_GetError() << std::endl;
		}
		width = nwidth;
		height = nheight;
	}

	void Init()
	{
		if (!(IMG_Init(IMG_INIT_PNG) & IMG_INIT_PNG)) {
			std::cout << "IMG_Init Error: " << IMG_GetError() << std::endl;
		}
	}

	void Load( const string& name) {
		int i = surfaces.size();
		const string path = "./resource/images/" + name;
		surfaces.push_back(IMG_Load(path.c_str()));
		if (!surfaces[i]) {
			std::cerr << "IMG_Load Error: " << IMG_GetError() << std::endl;

			layerCount = i + 1;
		}
	}

	void Upload() {

		//glGenTextures(1, &textureArrayID);
		//glBindTexture(GL_TEXTURE_2D_ARRAY, textureArrayID);
		//glTexStorage3D(GL_TEXTURE_2D_ARRAY, 1, GL_RGBA8, width, height, layerCount);*/

		//// Load each 2D texture into the array
		//for (int i = 0; i < layerCount; ++i) {
		//	glTexSubImage3D(GL_TEXTURE_2D_ARRAY, 0, 0, 0, i, width, width, 1, GL_RGBA8, GL_UNSIGNED_BYTE, surfaces[i]->pixels);
		//	SDL_FreeSurface(surfaces[i]);
		//}

		////glTexSubImage3D(GL_TEXTURE_2D_ARRAY, 0, 0, 0, 0, width, width, 1, GL_RGBA, GL_UNSIGNED_BYTE, surfaces[0]->pixels);

		//// Set texture parameters
		//glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		//glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		//glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_S, GL_REPEAT);
		//glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_T, GL_REPEAT);

		//surfaces.clear();
	}
};