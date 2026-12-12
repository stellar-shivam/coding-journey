#pragma once

int ImageCount = 0;
GLuint GlLoadImg(string name, bool mipmap, GLuint m_programID) {
	const int offset = 33984;
	int i = ImageCount;
	ImageCount++;
	glActiveTexture(offset + i);
	GLuint textureID;
	string path = "./resource/images/" + name;
	SDL_Surface* imgSurface = IMG_Load(path.c_str());
	if (imgSurface == nullptr) {
		LogConsole("Unable to load image: %s" + string(IMG_GetError()));
		return -1;
	}
	glGenTextures(1, &textureID);
	glBindTexture(GL_TEXTURE_2D, textureID);
	GLint internalFormat = (imgSurface->format->BytesPerPixel == 4) ? GL_RGBA : GL_RGB;
	GLenum format = (imgSurface->format->BytesPerPixel == 4) ? GL_RGBA : GL_RGB;
	glTexImage2D(GL_TEXTURE_2D, 0, internalFormat, imgSurface->w, imgSurface->h, 0, format, GL_UNSIGNED_BYTE, imgSurface->pixels);
	if (mipmap) {
		glGenerateMipmap(GL_TEXTURE_2D);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST_MIPMAP_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST_MIPMAP_LINEAR);
	}
	else {
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	}
	SDL_FreeSurface(imgSurface);
	string textureUniform = "u_texture" + to_string(i);
	glUniform1i(glGetUniformLocation(m_programID, textureUniform.c_str()), i);
	return textureID;
}

GLuint GlSurfImg(SDL_Surface* imgSurface, bool mipmap, GLuint m_programID) {
	const int offset = 33984;
	int i = ImageCount;
	ImageCount++;
	glActiveTexture(offset + i);
	GLuint textureID;
	if (imgSurface == nullptr) {
		LogConsole("No image to Surf");
		return -1;
	}
	glGenTextures(1, &textureID);
	glBindTexture(GL_TEXTURE_2D, textureID);
	GLint internalFormat = (imgSurface->format->BytesPerPixel == 4) ? GL_RGBA : GL_RGB;
	GLenum format = (imgSurface->format->BytesPerPixel == 4) ? GL_RGBA : GL_RGB;
	glTexImage2D(GL_TEXTURE_2D, 0, internalFormat, imgSurface->w, imgSurface->h, 0, format, GL_UNSIGNED_BYTE, imgSurface->pixels);
	if (mipmap) {
		glGenerateMipmap(GL_TEXTURE_2D);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST_MIPMAP_NEAREST);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	}
	else {
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	}
	//SDL_FreeSurface(imgSurface);
	string textureUniform = "u_texture" + to_string(i);
	glUniform1i(glGetUniformLocation(m_programID, textureUniform.c_str()), i);
	return textureID;
}

GLuint GlSurfImgCustom(SDL_Surface* imgSurface, bool mipmap, GLuint m_programID, int i) {
	const int offset = 33984;
	glActiveTexture(offset + i);
	GLuint textureID;
	if (imgSurface == nullptr) {
		LogConsole("No image to Surf");
		return -1;
	}
	glGenTextures(1, &textureID);
	glBindTexture(GL_TEXTURE_2D, textureID);
	GLint internalFormat = (imgSurface->format->BytesPerPixel == 4) ? GL_RGBA : GL_RGB;
	GLenum format = (imgSurface->format->BytesPerPixel == 4) ? GL_RGBA : GL_RGB;
	glTexImage2D(GL_TEXTURE_2D, 0, internalFormat, imgSurface->w, imgSurface->h, 0, format, GL_UNSIGNED_BYTE, imgSurface->pixels);
	if (mipmap) {
		glGenerateMipmap(GL_TEXTURE_2D);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST_MIPMAP_NEAREST);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	}
	else {
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	}
	//SDL_FreeSurface(imgSurface);
	string textureUniform = "u_texture" + to_string(i);
	glUniform1i(glGetUniformLocation(m_programID, textureUniform.c_str()), i);
	return textureID;
}