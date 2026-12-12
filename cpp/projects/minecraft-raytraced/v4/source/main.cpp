#define GLEW_STATIC
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <GL/glew.h>
#include <glm/glm.hpp>
#include <iostream>
#include <thread>
#include <vector>
#include <imgui/imgui.h>
#include <imgui/imgui_impl_sdl2.h>
#include <imgui/imgui_impl_opengl3.h>
#include "Utility.hpp"
#include "Window.hpp"
#include "Mesh.hpp"
#include "Shader.hpp"
#include "Camera.hpp"
#include "World.hpp"
#include "Brickmap.hpp"
//#include "TextureManager.hpp"
#undef main
using namespace std;

//GLOBAL VARIABLES---------------------------------------------------------------//
bool program_exit = false;
const int chunk_block_capacity = 16; //per axis
const ivec3 chunk_number = ivec3(32,16,32);
//TextureManager textures;
World world = World(chunk_number* chunk_block_capacity);
Brickmap brickmap = Brickmap( &world, 8);
vec2 offset = vec2(0);

shared_ptr<Shader> RendererShader;
shared_ptr<Shader> ComputeShader;
vector <GLuint> textures;

Window *window;
vec2 mouse_delta;
bool mouse_hide = false;
SDL_Event event;
const Uint8* keyboard;
Uint32 frameTick = 0, lastFrameTick = 0;
Uint32 updateTick = 0, lastUpdateTick = 0;
float delta;
bool GenerateNewWorld = true;
int viewMode = 1;
float uTimeSkip = 24.0f;
FPSCounter fpsCounter;
float view = 300;

Camera cam(vec3(world.size) * 0.5f + 0.1f);
vec3 lighto = vec3(1000);
vec3 lightDir = vec3(0);
GLuint texture_dataID = 0;


//FUNCTIONS-----------------------------------------------------------------------------//
GLuint LoadIMG(string name) {
	const int offset = 33984;
	static int i = -1;
	++i;
	glActiveTexture(offset + i);
	GLuint textureID;
	string path = "./resource/images/" + name;
	SDL_Surface *imgsurface = IMG_Load(path.c_str());
	if (imgsurface == nullptr) {
		return -1;
	}
	glGenTextures(1, &textureID);
	glBindTexture(GL_TEXTURE_2D, textureID);
	GLint internalFormat = (imgsurface->format->BytesPerPixel == 4) ? GL_RGBA : GL_RGB;
	GLenum format = (imgsurface->format->BytesPerPixel == 4) ? GL_RGBA : GL_RGB;
	glTexImage2D(GL_TEXTURE_2D, 0, internalFormat, imgsurface->w, imgsurface->h, 0, format, GL_UNSIGNED_BYTE, imgsurface->pixels);
	glGenerateMipmap(GL_TEXTURE_2D);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	GLfloat aniso = 0.0f;
	glGetFloatv(GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT, &aniso);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY_EXT, aniso);
	GLfloat maxLodBias;
	glGetFloatv(GL_MAX_TEXTURE_LOD_BIAS, &maxLodBias);
	RendererShader->SetUniform("maxLod", maxLodBias);
	SDL_FreeSurface(imgsurface);
	string textureUniform = "textureData" + to_string(i);
	glUniform1i(glGetUniformLocation(RendererShader->m_programID, textureUniform.c_str()), i);
	return textureID;
}

void Update();
void ManageWorld();
void RenderUpdateUI();

int main(int argc, char** argv) {
	cam.pos.y = world.size.y * 3 / 4;
	cam.walkspeed *= 0.5;
	cam.sprintspeed *= 2;
	cam.sensivity = 0.5;
	SDL_Init(SDL_INIT_EVERYTHING);

	int downscale = 2;
	window = new Window(1920 / downscale, 1080 / downscale, "Voxel Tracer", (downscale == 1), true);
	const float aspectRatio = (float)window->m_height / window->m_width;

	glewExperimental = GL_TRUE;
	if (glewInit() != GLEW_OK) {
		cout << "Glew Init failed!" << endl;
	}
	
	glClearColor(0.0f, 0.0f, 0.0f, 1.0f);

	vector <vec3> vertices =
	{
		vec3(-1, -1, 0),
		vec3(-1, 1, 0),
		vec3(1, 1, 0),
		vec3(1, 1, 0),
		vec3(1, -1, 0),
		vec3(-1, -1, 0)
	};

	Mesh screen(vertices);


	// TODO - screen space relection
	// TODO - fast shadows
	RendererShader = Shader::Load("VertexShader.glsl", "FragmentShader.glsl");
	ComputeShader = Shader::Load("ComputeShader.glsl");

	if (!(IMG_Init(IMG_INIT_PNG) & IMG_INIT_PNG)) {
		std::cout << "IMG_Init Error: " << IMG_GetError() << std::endl;
		SDL_Quit();
		return 1;
	}

	// Create texture to store the output
	const int computeDownscale = 4;
	GLuint computeShaderOutputTexture;
	glGenTextures(1, &computeShaderOutputTexture);
	glBindTexture(GL_TEXTURE_2D, computeShaderOutputTexture);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA32F, window->m_width / computeDownscale, window->m_height / computeDownscale, 0, GL_RGBA, GL_FLOAT, NULL);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glBindTexture(GL_TEXTURE_2D, 0);
	
	ComputeShader->Bind();
	glBindImageTexture(0, computeShaderOutputTexture, 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_RGBA32F);

	RendererShader->Bind();
	LoadIMG("water_normal.jpeg");
	LoadIMG("grass_normal2.jpeg");
	LoadIMG("sand_normal.jpeg");
	LoadIMG("ice_normal.jpg");

	glActiveTexture(GL_TEXTURE4);
	glBindTexture(GL_TEXTURE_2D, computeShaderOutputTexture);
	glUniform1i(glGetUniformLocation(RendererShader->m_programID, "ComputeShaderTexture"), 4);

	// Setup Dear ImGui context
	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	ImGuiIO& io = ImGui::GetIO(); (void)io;
	ImGui::StyleColorsDark();
	ImGui_ImplSDL2_InitForOpenGL(window->m_window, window->m_context);
	ImGui_ImplOpenGL3_Init("#version 130");

	SharedResource::SetUniform("view", float(0));
	SharedResource::SetUniform("aspectRatio", aspectRatio);
	RendererShader->Bind();

	if(mouse_hide)
		SDL_SetRelativeMouseMode(SDL_TRUE);
	brickmap.GenerateData();
	SharedResource::SetUniform("brickmapSize", brickmap.size);
	SharedResource::SetUniform("brickmapCapacity", brickmap.blockPerBrick);
	thread ManageWorldThread(ManageWorld);

	while (!program_exit) {
		Update();
		// Start the ImGui frame
		ImGui_ImplOpenGL3_NewFrame();
		ImGui_ImplSDL2_NewFrame();
		ImGui::NewFrame();

		// Your ImGui code here
		RenderUpdateUI();

		// Rendering
		ImGui::Render();
		glViewport(0, 0, (int)io.DisplaySize.x, (int)io.DisplaySize.y);

		ComputeShader->Bind();
		glDispatchCompute((window->m_width / computeDownscale) / 16, (window->m_height / computeDownscale) / 16, 1);
		glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT);

		RendererShader->Bind();
		glClearColor(0.45f, 0.55f, 0.60f, 1.00f);
		glClear(GL_COLOR_BUFFER_BIT);
		screen.Draw();
		ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
		window->SwapBuffers();
		fpsCounter.update();
	}

	ManageWorldThread.join();
	SDL_SetRelativeMouseMode(SDL_FALSE);
	SDL_Quit();
	return 0;
}

void ManageWorld() {
	SDL_Delay(10);
	vec2 oldOffset = vec2(1000);
	while (!program_exit) {
		if (GenerateNewWorld) //|| oldOffset != offset) 
		{
			vec2 transoffset = ivec2(offset) / brickmap.blockPerBrick;
			world.Generate(transoffset + float(INT16_MAX));
			brickmap.Generate();
			//brickmap.Optimize(8);
			GenerateNewWorld = false;
			oldOffset = offset;
		}
	}
}

void Update() {

	//World Updates
	if (brickmap.readyForUpload)
		view = float(world.size.x / 2);

	brickmap.Update();

	//Get delta
	frameTick = SDL_GetTicks();
	delta = (frameTick - lastFrameTick) / 16.0f;
	lastFrameTick = frameTick;

	//Events
	while (SDL_PollEvent(&event)) {
		ImGui_ImplSDL2_ProcessEvent(&event);
		if (event.type == SDL_QUIT) {
			program_exit = true;
			world.programExit = true;
			brickmap.programExit = true;
		}
	}

	//Keyboard Events
	keyboard = SDL_GetKeyboardState(NULL);
	if (keyboard[SDL_SCANCODE_ESCAPE])
	{
		program_exit = true;
		world.programExit = true;
		brickmap.programExit = true;
	}

	if (keyboard[SDL_SCANCODE_LCTRL])
	{
		updateTick = SDL_GetTicks();
		float tickDiff = updateTick - lastUpdateTick;
		if (tickDiff >= 200) {
			lastUpdateTick = updateTick;
			if (!mouse_hide) {
				SDL_SetRelativeMouseMode(SDL_TRUE);
				mouse_hide = true;
			}
			else {
				SDL_WarpMouseInWindow(window->m_window, window->m_width / 2, window->m_height / 2);
				SDL_SetRelativeMouseMode(SDL_FALSE);
				mouse_hide = false;
			}
		}
	}

	if(keyboard[SDL_SCANCODE_0])
	GenerateNewWorld = true;

	if (keyboard[SDL_SCANCODE_E])
		uTimeSkip += 1.0f;

	/*if (keyboard[SDL_SCANCODE_K])
	{
		updateTick = SDL_GetTicks();
		float tickDiff = updateTick - lastUpdateTick;
		if (tickDiff >= 200) {
			lastUpdateTick = updateTick;
			shaderDebug++;
			if (shaderDebug > shaderDebugLevels) {
				shaderDebug = 0;
			}
			RendererShader->SetUniform("debug", shaderDebug);
		}
	}*/

	vec2 moveoff = vec2(keyboard[SDL_SCANCODE_RIGHT] - keyboard[SDL_SCANCODE_LEFT],
		keyboard[SDL_SCANCODE_UP] - keyboard[SDL_SCANCODE_DOWN]);

	/*offset.x += moveoff.x * delta * 0.2;
	offset.y += moveoff.y * delta * 0.2;*/


	if (keyboard[SDL_SCANCODE_F])
	{
		float degreeToRadian = 1.0 / 57.2957795;
		float sinrotH = sin(cam.rot.x * degreeToRadian);
		float cosrotH = cos(cam.rot.x * degreeToRadian);
		float sinrotV = sin(cam.rot.y * degreeToRadian);
		float cosrotV = cos(cam.rot.y * degreeToRadian);

		lighto = cam.pos;
		lightDir = vec3(sinrotH * cosrotV, sinrotV, cosrotH * cosrotV);
	}

	//lighto += ( (lightDir * 5.0f) + vec3(0, -9.8, 0) ) * delta;

	//Camera Events
	int dx, dy;
	SDL_GetRelativeMouseState(&dx, &dy); //Removing mouse_delta jittering
	mouse_delta.x += (float(dx) - mouse_delta.x) * 0.7;
	mouse_delta.y += (float(dy) - mouse_delta.y) * 0.7;

	vec3 move = vec3(keyboard[SDL_SCANCODE_D] - keyboard[SDL_SCANCODE_A],
		keyboard[SDL_SCANCODE_SPACE] - keyboard[SDL_SCANCODE_C],
		keyboard[SDL_SCANCODE_W] - keyboard[SDL_SCANCODE_S]);

	vec3 rot = vec3(mouse_delta * (1/delta), 0.0f) * float(mouse_hide);

	vec3 oldCamPos = cam.pos;
	cam.Update(move * delta, rot * delta, keyboard[SDL_SCANCODE_LSHIFT]);
	float uTime = (float)SDL_GetTicks() / 1000.0f;
	cam.rot.z += (keyboard[SDL_SCANCODE_4] - keyboard[SDL_SCANCODE_3]) * delta * cam.sensivity * 0.3;


	if (keyboard[SDL_SCANCODE_1]) {
		updateTick = SDL_GetTicks();
		float tickDiff = updateTick - lastUpdateTick;
		if (tickDiff >= 200) {
			lastUpdateTick = updateTick;
			if (!viewMode) {
				cam.pos.y += 20;
				viewMode = true;
			}
			else {
				viewMode = false;
			}
		}
	}
	if (viewMode == 0) {
		int height = world.GetHeightAtPos(floor(cam.pos.x), floor(cam.pos.z)) + 2;
		cam.pos.y += max(min((height - cam.pos.y) * 0.8, 1.0), -2.0);
		if (cam.pos.y < height) {
			cam.pos.x = oldCamPos.x;
			cam.pos.z = oldCamPos.z;
		}
	}


	//Shader Updates
	RendererShader->SetUniform("u_time", uTime);
	RendererShader->SetUniform("u_timeskip", uTimeSkip);
	SharedResource::SetUniform("cam", cam.pos);
	SharedResource::SetUniformV2("offsetWorld", offset);
	SharedResource::SetUniform("camrot", cam.rot);
	//RendererShader->SetUniform("load", world.progress);
}

void RenderUpdateUI() {
	static bool simple = true, outline = true, reflection = true;
	static float fov = 1.5, fog = 0.03, sphericalAmplitude = 0.2, gamma = 0.7;
	static vec3 skyColDay = vec3(0.4, 0.7, 0.9), skyColNight = vec3(0.0, 0.0, 0.1), lightColLate = vec3(1, 1, 1.0), lightColEarly = vec3(1.0, 1.0, 1.0);
	static int debug = 0;

	ImGui::Begin("FPS");
	string fps = "FPS - ";
	fps += to_string(fpsCounter.fps);
	ImGui::Text(fps.c_str());
	string d = "Delta - ";
	d += to_string(int(delta*16));
	d += " ms";
	ImGui::Text(d.c_str());
	ImGui::End();

	RendererShader->Bind();
	ImGui::Begin("Utility Window");
	ImGui::Checkbox("Ray tracing", &simple);
	RendererShader->SetUniform("simple", !simple);
	ImGui::Checkbox("Outline", &outline);
	RendererShader->SetUniform("outline", outline);
	ImGui::Checkbox("Reflections", &reflection);
	RendererShader->SetUniform("reflection", reflection);

	static int debugLev = 6;
	ImGui::SliderInt("Debug", &debug, 0, debugLev); //debug
	debug = debug - (ImGui::IsKeyPressed(ImGuiKey_K) - ImGui::IsKeyPressed(ImGuiKey_L));
	if (debug > debugLev) debug = debug % (debugLev + 1);
	else if (debug < 0) debug = debugLev;
	SharedResource::SetUniform("debug", debug);

	static int sm = 0;
	RendererShader->Bind();
	ImGui::SliderInt("sm", &sm, 0, 100); //debug
	RendererShader->SetUniform("sm", sm);

	ImGui::SliderFloat("View Distance", &view, 0, 3000);
	SharedResource::SetUniform("view", view);
	ImGui::SliderFloat("FOV", &fov, 0.1, 3);
	SharedResource::SetUniform("fov", fov);
	RendererShader->Bind();
	ImGui::SliderFloat("Fog Amlifier", &fog, 0, 1);
	RendererShader->SetUniform("fog", fog);
	ImGui::SliderFloat("Exposure", &gamma, 0, 1);
	RendererShader->SetUniform("gamma", gamma);
	ImGui::SliderFloat("Spherical Lens", &sphericalAmplitude, 0, 1);
	ImGui::End();


	RendererShader->Bind();
	ImGui::Begin("Level");
	static float scc[3] = {0,434,0};
	//ImGui::ColorEdit3("sun", scc);
	ImGui::DragFloat3("sun", scc);
	RendererShader->SetUniform("sunPos", scc);
	ImGui::End();
}
