#include <iostream>
#include <cmath>
#include <SDL.h>
#include <chrono>
#include <cstdlib>
#include <ctime>
#include <imgui.h>
#include <imgui_impl_sdl2.h>
#include <imgui_impl_sdlrenderer2.h>
#include <vector>
#undef main
#include <vector.h>
#include <utility.h>
#include <ray.h>
using namespace std;
using namespace std::chrono;


//GLobal Variable
bool debug = 1;
SDL_Renderer *renderer = NULL;
SDL_Window *window = NULL;
const unsigned short int SCREEN_WIDTH = 720, SCREEN_HEIGHT = 480;
unsigned short int SURFACE_WIDTH = SCREEN_WIDTH, SURFACE_HEIGHT = SCREEN_HEIGHT;
unsigned int SURFACE_AREA;
float SCREEN_RATIO = 1.0f;
int blockIndex = 1, blockSize = 16 , blockSelected = 0;
const Uint8* keyboard;
const unsigned short int GridWidth = 64, GridHeight = 64, GridDepth = 64;
uint8_t ***Grid;
bool Collided = 0;

float CameraRotHorizontal = 0.001f, CameraRotVertical = 0.0f;
float CameraRotHorizontalLast = 0.0f, CameraRotVerticalLast = 0.0f;
float viewDist = 750.0f, resolution = 3.0f;
float sinRotH, cosRotH, sinRotV, cosRotV, sinRotH90, cosRotH90, sinRotV90, cosRotV90;
float srhMcrv, crv90Msrh, crhMcrv, crv90Mcrh;
SDL_Surface* surface;
SDL_Texture *texture;
unsigned int *pixels;
SDL_Rect ScreenDim;
SDL_Event event;
FPSCounter fpsCounter;
bool reRenderScene = 1;
Uint32 currentFrame, lastFrame;
float delta, speed = 5.0f;
unsigned int i, Time, lTime;

vec2f *RayOffsetList;
unsigned short int numBlocks = 7;
vec3f AlbedoList[] ={{0, 0, 0}, //Trans
					{1, 0, 0}, //Red
					{0, 1, 0}, //Green
					{0, 0, 1}, //Deep blue
					{1, 1, 0}, //Yellow
					{1, 1, 1}, //White
					{0, 1, 1}}; //Blue
					
vec3f NormalList[] = {{0, 0, 0}, //None
					{1, 0, 0}, //Right
					{-1, 0, 0}, //Left
					{0, 1, 0}, //Up
					{0, -1, 0}, //Down
					{0, 0, 1}, //Front
					{0, 0, -1}}; //Back
					
vec3f ZeroVec3f = {0, 0, 0};
vec3f cam = {100, 100, -50};
vec3f camTruncated;
vec3f camLast = {0, 0, -1000};
vec3f skyColor = {0.6, 0.85, 1};
vec3f lightColor = {1, 1, 0};
vec3f shadowColor;
float fogStart = viewDist*0.3;
float shade = 0.9;
float shine = 0.5;
bool bShadow = 1;
bool bReflection = 1;
Ray lightsource1;
Ray r;

void Initialize();
void UpdateGame();
void RenderGame();
void Quit();
void GenerateDefaultWorld();
void GetGridIndexAt(float x, float y, float z);
void PlaceBlockAt(int BlockSelected,int x, int y, int z);
void CheckCollisionAt(int x, int y, int z);
void PerPixel();


int main(int argc, char * argv[]){
	
	Initialize();
	//GenerateDefaultWorld();
	
	//Game Loop
	while(!(event.type == SDL_QUIT || keyboard[SDL_SCANCODE_ESCAPE])){
		UpdateGame();
		if(reRenderScene)
			RenderGame();
	}
	
    Quit();
}

void Initialize(){
	SDL_Init(SDL_INIT_VIDEO);
	
	window = SDL_CreateWindow( "SDL Tutorial", SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED, SCREEN_WIDTH, SCREEN_HEIGHT, SDL_WINDOW_SHOWN );
	renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
	
	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	ImGuiIO& io = ImGui::GetIO(); (void)io;
	
	ImGui_ImplSDL2_InitForSDLRenderer(window, renderer);
	ImGui_ImplSDLRenderer2_Init(renderer);
	
	keyboard = SDL_GetKeyboardState(NULL);
	srand(static_cast<unsigned>(time(0)));
	ScreenDim = {0,0,SCREEN_WIDTH, SCREEN_HEIGHT};
	SCREEN_RATIO = ((float)SCREEN_HEIGHT/SCREEN_WIDTH);
	
	Uint32 rmask, gmask, bmask, amask;
	rmask = 0xff000000;
	gmask = 0x00ff0000;
	bmask = 0x0000ff00;
	amask = 0x000000ff;
	
	SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
	surface = SDL_CreateRGBSurface(0, int(SCREEN_WIDTH/resolution), int(SCREEN_HEIGHT/resolution), 32, rmask, gmask, bmask, amask);
	pixels = (unsigned int*)surface->pixels;
	SURFACE_WIDTH = surface->w;
	SURFACE_HEIGHT = surface->h;
	SURFACE_AREA = SURFACE_WIDTH*SURFACE_HEIGHT;
	
	RayOffsetList = new vec2f[SURFACE_WIDTH*SURFACE_HEIGHT];
	for (int y = 0; y < SURFACE_HEIGHT; ++y){
		for (int x = 0; x < SURFACE_WIDTH; ++x){
			float u = (float)x/surface->w;
			float v = (float)(SURFACE_HEIGHT-y)/surface->h;
			u = (u*2 - 1)*0.6;
			v = (v*2 - 1)*0.6*SCREEN_RATIO;
			RayOffsetList[x+y*SURFACE_WIDTH] = {u, v};
		}
	}
	
	lightsource1.pos = {6000, 10000, 1000};
	lightsource1.dir = {-1, -1, -1};
	lightsource1.dir.normalize();

	shadowColor = lightColor *0.1;
	
	Grid = new uint8_t**[GridWidth];
	for(int x = 0; x < GridWidth; ++x){
		Grid[x] = new uint8_t*[GridHeight];
		for(int y = 0; y < GridHeight; ++y){
			Grid[x][y] = new uint8_t[GridDepth];
			for(int z = 0; z < GridHeight; ++z){
				Grid[x][y][z] = Random(0, 7);
			}
		}
	}

	RayCastInitWorld(Grid, GridWidth, GridHeight, GridDepth);
}

void UpdateGame(){
	currentFrame = SDL_GetTicks();
	delta = (currentFrame - lastFrame)/16.0f;
	lastFrame = currentFrame;
	
	//Backend
	SDL_PollEvent(&event);
	keyboard = SDL_GetKeyboardState(NULL);
	fpsCounter.update();
	ImGui_ImplSDL2_ProcessEvent(&event);
	
	//In Game
	CameraRotHorizontal += (keyboard[SDL_SCANCODE_RIGHT] - keyboard[SDL_SCANCODE_LEFT])*5*delta;
	CameraRotVertical += (keyboard[SDL_SCANCODE_UP] - keyboard[SDL_SCANCODE_DOWN])*5*delta;
	cam.x += (keyboard[SDL_SCANCODE_W] - keyboard[SDL_SCANCODE_S])*speed*sin(CameraRotHorizontal/57.29)*delta;
	cam.x += (keyboard[SDL_SCANCODE_D] - keyboard[SDL_SCANCODE_A])*speed*sin((CameraRotHorizontal+90)/57.29)*delta;
	cam.z += (keyboard[SDL_SCANCODE_W] - keyboard[SDL_SCANCODE_S])*speed*cos(CameraRotHorizontal/57.29)*delta;
	cam.z += (keyboard[SDL_SCANCODE_D] - keyboard[SDL_SCANCODE_A])*speed*cos((CameraRotHorizontal+90)/57.29)*delta;
	cam.y += (keyboard[SDL_SCANCODE_SPACE] - keyboard[SDL_SCANCODE_LCTRL])*speed*delta;
	if(camLast != cam || CameraRotHorizontalLast != CameraRotHorizontal || CameraRotVerticalLast != CameraRotVertical || debug){
		reRenderScene = 1;
		camLast = cam;
    	CameraRotHorizontalLast = CameraRotHorizontal;
		CameraRotVerticalLast = CameraRotVertical;
	}
	Time += delta;
		
	//Fill Blocks
	if(keyboard[SDL_SCANCODE_F]){
		int x = int(cam.x/blockSize),
			y = int(cam.y/blockSize),
			z = int(cam.z/blockSize);
		//int i = int(int(cam.x/blockSize) + (int(cam.y/blockSize) * GridWidth) + (int(cam.z/blockSize) *GridWidth*GridHeight));
		if(x >= 0 && x < GridWidth && y >= 0 && y < GridHeight && z >= 0 && z < GridDepth){
			Grid[x][y][z] = 1;
			reRenderScene = 1 ;
		}
	}
	//Change Lighting
	if(keyboard[SDL_SCANCODE_G]){
		reRenderScene = 1;
		lightsource1.pos = cam;
	}
	
	for(int x = 0; x < GridWidth; x++)
		for(int y = 0; y < GridHeight; y++)
			for(int z = 0; z < GridDepth; z++){
				if (Grid [x][y][z] > 0){
					if(y-1 > 0){
						if (Grid [x][y-1][z] == 0){
							Grid [x][y-1][z] = Grid [x][y][z];
							Grid [x][y][z] = 0;
						}
					}
				}
			}
}

void PerPixel(){
	float u = RayOffsetList[i].x;
	float v = RayOffsetList[i].y;
	float depthBuffer = 100000;
	
	//Render cubes
	
	
	r.pos = camTruncated;
	r.dir = {srhMcrv + sinRotH90 * u + crv90Msrh * v,
			sinRotV + sinRotV90 * v,
			crhMcrv + cosRotH90 * u + crv90Mcrh * v};
	vec3f iDir = r.dir;

	RayCastBlock(r, blockSize, viewDist, 1);
	if(rayCollided){
		float dist = rayHitDistance*blockSize;
		r.pos = cam + (r.dir * (dist-1.0f));
		depthBuffer = dist;
		
		//albedo
//		vec3f color;
//		{
//		Timer timer;
//		color = AlbedoList[rayHitBlockId] * (rayHitBlockId < numBlocks);
//		}
		vec3f color = {0, 0, 0};
		if(rayHitBlockId < numBlocks)
			color = AlbedoList[rayHitBlockId];
		
		//normal
		vec3f normal = NormalList[rayHitBlockFace];
		
		//Reflections
//		if(rayHitBlockId == 6 && bReflection && 0){
//			r.dir = r.dir - normal*2.0f*(DotProduct(r.dir, normal));
//			r.dir.normalize();
//			RayCastBlock(r, blockSize, viewDist/3, 0);
//			if(rayCollided){
//				vec3f color2;
//				if(rayHitBlockId == 1)
//					color2 = {1, 0, 0};
//				else if(rayHitBlockId == 2)
//					color2 = {0, 1, 0};
//				else if(rayHitBlockId == 3)
//					color2 = {0, 0, 1};
//				else if(rayHitBlockId == 4)
//					color2 = {1, 1, 0};
//				else if(rayHitBlockId == 6)
//					color2 = {0, 0, 0};
//				else
//					color2 = {0, 1, 1};
//				
//				
//				color = Lerp(color, color2, 0.2);
//			}
//			else{
//				color = Lerp(color, skyColor, 0.2);
//			}
//		}
		
		//Refraction
		
		//lighting
		r.dir = lightsource1.pos - r.pos;
		r.dir.normalize();
		float light = max(DotProduct(normal, r.dir), 0.0f);
//		
//		color = Lerp(color, shadowColor, shade);
////		Lerp2(color, shadowColor, shade);
////		
		if( light < 0.2f)
			color = Lerp(color, shadowColor, shade);
		else if(bShadow){
			RayCastBlock(r, blockSize, min(viewDist, Distance(r.pos, lightsource1.pos)), 0);
			if(rayCollided)
				color = Lerp(color, shadowColor, shade);
			else
				color = Lerp(color, lightColor*light, light*shine);
		}
		else
			color = Lerp(color, lightColor*light, light*shine);
//			

		
		//Fog effect
		float depth = 0;
		if (dist > fogStart){
			depth = ((dist - fogStart)/viewDist);
			color = Lerp(color, skyColor, depth);
		}
		
		//Rendering
		Uint8 r = color.x*255, g = color.y*255, b = color.z*255, a = 255;
		Uint32 c = 0x000000ff | (r << 24) | (g << 16) | (b << 8) | (a);
		pixels[i] = c;
		
	}

	//Rendering Sun
	vec3f pos = lightsource1.pos;
	vec3f ray = cam - pos;
  	vec3f rayDir = iDir;
	float radius = 10;
	float a = DotProduct(rayDir, rayDir);
	float b = 2*DotProduct(ray, rayDir);
	float c = DotProduct(ray, ray) - (radius * radius);
	
	float D = (b * b) - (4 * a * c);
	if(D >= 0){
		float t = (-b - sqrt(D))/(2*a);
		if (t < 0 || t > depthBuffer)
			return;
		vec3f color2 = lightColor;
		Uint8 r = color2.x*255, g = color2.y*255, b = color2.z*255, a = 255;
		Uint32 c = 0x000000ff | (r << 24) | (g << 16) | (b << 8) | (a);
		pixels[i] = c;
	}
}

void RenderGame(){
	ImGui_ImplSDLRenderer2_NewFrame();
	ImGui_ImplSDL2_NewFrame();
	ImGui::NewFrame();

	float col[3] = { lightColor.x, lightColor.y, lightColor.z};
	float col2[3] = { skyColor.x, skyColor.y, skyColor.z};
	
	ImGui::Begin("Settings");
	
	//ImGui::Text("Hello, World!");
	ImGui::Text(("FPS: " + to_string(fpsCounter.fps)).c_str());
	ImGui::SliderFloat("View Distance", &viewDist, 5, 2000);
	ImGui::SliderFloat("Camera Speed", &speed, 1, 20);
	ImGui::SliderInt("Chunk Skip", &nskip, 1, 64);
	ImGui::ColorEdit3("Light Color", col);
	ImGui::ColorEdit3("Sky Color", col2);
	
	ImGui::End();
	
	ImGui::Render();
	
	lightColor = {col[0], col[1], col[2]};
	skyColor = {col2[0], col2[1], col2[2]};
	
	//Sky 
	SDL_SetRenderDrawColor(renderer, skyColor.x*255, skyColor.y*255, skyColor.z*255, 255);
    SDL_RenderClear(renderer);
	
	//Backend
    SDL_LockSurface(surface);
	SDL_memset(pixels, 0, surface->h * surface->pitch);
	SDL_UnlockSurface(surface);
    
    //Pre rendering calculations
	sinRotH = sin(CameraRotHorizontal/57.29f);
	cosRotH = cos(CameraRotHorizontal/57.29f);
	sinRotV = sin(CameraRotVertical/57.29f);
	cosRotV = cos(CameraRotVertical/57.29f);
	sinRotH90 = sin((CameraRotHorizontal+90.0f)/57.29f);
	cosRotH90 = cos((CameraRotHorizontal+90.0f)/57.29f);
	sinRotV90 = sin((CameraRotVertical+90.0f)/57.29f);
	cosRotV90 = cos((CameraRotVertical+90.0f)/57.29f);
	
	srhMcrv = sinRotH * cosRotV;
	crv90Msrh = cosRotV90 * sinRotH;
	crhMcrv = cosRotH * cosRotV;
	crv90Mcrh = cosRotV90 * cosRotH;

	/*r.dir = { srhMcrv + sinRotH90 * u + crv90Msrh * v,
			sinRotV + sinRotV90 * v,
			crhMcrv + cosRotH90 * u + crv90Mcrh * v };*/
	
	camTruncated = cam/blockSize;
	
	for (i = 0; i < SURFACE_AREA; ++i){
		PerPixel();
	}
    
    //Display
    texture =  SDL_CreateTextureFromSurface(renderer,surface);
    SDL_RenderCopy(renderer, texture, NULL, &ScreenDim);
    reRenderScene = 0;
    
    ImGui_ImplSDLRenderer2_RenderDrawData(ImGui::GetDrawData(), renderer);
    
    SDL_RenderPresent(renderer);
}

void Quit(){
	ImGui_ImplSDLRenderer2_Shutdown();
	ImGui_ImplSDL2_Shutdown();
	ImGui::DestroyContext();
	SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
}

void GenerateDefaultWorld(){
	for(int x = 0; x < GridWidth; ++x){
		for(int y = 0; y < GridHeight; ++y){
			for(int z = 0; z < GridHeight; ++z){
				Grid[x][y][z] = Random(0, 7);
			}
		}
	}
}

