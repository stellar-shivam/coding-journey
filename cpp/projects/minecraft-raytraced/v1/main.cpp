#include <iostream>
#include <cmath>
#include <SDL.h>
#include <chrono>
#include <cstdlib>
#include <ctime>
#include <vector>
#include <thread>
#include <future>
#undef main
#define PixelIterator 0
#include "vector.h"
#include "utility.h"
#include "ray.h"
using namespace std;
using namespace std::chrono;


//GLobal Variable
bool debug = 1;
SDL_Renderer *renderer = NULL;
SDL_Window *window = NULL;
int SCREEN_WIDTH = 720, SCREEN_HEIGHT = 480;
int SURFACE_WIDTH = 720, SURFACE_HEIGHT = 480;
float SCREEN_RATIO = 1; 
int blockIndex = 1, blockSize = 16 , blockSelected = 0;
const Uint8* keyboard;
const int GridWidth = 100, GridHeight = 100, GridDepth = 100;
int Grid [ GridWidth *GridHeight *GridDepth ];
bool Collided = 0;
float CameraRotHorizontal = 0.01, CameraRotVertical = 0;
float CameraRotHorizontalLast = 0, CameraRotVerticalLast = 0;
float viewDist = 750, resolution = 4;
//float viewX = 0, viewY = 0;
float sinRotH, cosRotH, sinRotV, cosRotV, sinRotH90, cosRotH90, sinRotV90, cosRotV90;
SDL_Surface* surface;
SDL_Texture *texture;
unsigned int *pixels;
SDL_Rect ScreenDim;
int n = 0;
bool *pixelCheck;
SDL_Event event;
FPSCounter fpsCounter;
int *buffer, bufferSize, bufferRes = 10;
bool reRenderScene = 1;
const int numThreads = 2;
vector<std::future<void>> m_futures;

vec3f ZeroVec3f = {0, 0, 0};
vec3f cam = {100, 100, -50};
vec3f camLast = {0, 0, -1000};
vec3f skyColor = {0.6, 0.85, 1};
vec3f lightColor = {1, 1, 0};
vec3f shadowColor;
float fogStart = viewDist*0.3;
float shade = 0.9;
float shine = 0.8;
bool bShadow = 1;
bool bReflection = 1;
Ray lightsource1;

void Initialize();
void UpdateGame();
void RenderGame();
void Quit();
void GenerateDefaultWorld();
void GetGridIndexAt(float x, float y, float z);
void PlaceBlockAt(int BlockSelected,int x, int y, int z);
void CheckCollisionAt(int x, int y, int z);
void PerPixel(int x,int y);
void PerPixelThreaded(int x,int y, int id);

void RenderHalfScreen(int id){
//	if(id > 0)
		//return;
 	//Timer timer;
	int maxY = (id*surface->h/numThreads) + (surface->h/numThreads);
	for (int viewY = (id*surface->w/numThreads); viewY < maxY; viewY++){
		for (int viewX = 0; viewX < surface->w; viewX++){
			PerPixelThreaded(viewX, viewY, id);
		}
	}
	//cout << "Thread" << id << endl;
}


int main(int argc, char * argv[]){
	
	Initialize();
	GenerateDefaultWorld();
	
	//Game Loop
	while(!(event.type == SDL_QUIT || keyboard[SDL_SCANCODE_ESCAPE])){
		UpdateGame();
		RenderGame();	
	}
	
    Quit();
}

void Initialize(){
	SDL_Init(SDL_INIT_VIDEO);
	
	window = SDL_CreateWindow( "SDL Tutorial", SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED, SCREEN_WIDTH, SCREEN_HEIGHT, SDL_WINDOW_SHOWN );
	renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
	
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
	
	lightsource1.pos = {6000, 10000, 1000};
	lightsource1.dir = {-1, -1, -1};
	lightsource1.dir.normalize();
	
	pixelCheck = new bool [surface->w*surface->h];
	bufferSize = int(surface->w/bufferRes*surface->h);
	buffer = new int [bufferSize];
	for(int i = 0; i < bufferSize; i++){
		buffer [i] = 0;
	}
	
	RayCastInitWorld(Grid, GridWidth, GridHeight, GridDepth);
	RayCastInitWorldThreaded(Grid, GridWidth, GridHeight, GridDepth, numThreads);
	shadowColor = lightColor *0.1;
}

void UpdateGame(){
	//Backend
	SDL_PollEvent(&event);
	keyboard = SDL_GetKeyboardState(NULL);
	fpsCounter.update();
	
	//In Game
	CameraRotHorizontal += (keyboard[SDL_SCANCODE_RIGHT] - keyboard[SDL_SCANCODE_LEFT])*5;
	CameraRotVertical += (keyboard[SDL_SCANCODE_UP] - keyboard[SDL_SCANCODE_DOWN])*5;
	cam.x += (keyboard[SDL_SCANCODE_W] - keyboard[SDL_SCANCODE_S])*3*sin(CameraRotHorizontal/57.29);
	cam.x += (keyboard[SDL_SCANCODE_D] - keyboard[SDL_SCANCODE_A])*3*sin((CameraRotHorizontal+90)/57.29);
	cam.z += (keyboard[SDL_SCANCODE_W] - keyboard[SDL_SCANCODE_S])*3*cos(CameraRotHorizontal/57.29);
	cam.z += (keyboard[SDL_SCANCODE_D] - keyboard[SDL_SCANCODE_A])*3*cos((CameraRotHorizontal+90)/57.29);
	cam.y += (keyboard[SDL_SCANCODE_SPACE] - keyboard[SDL_SCANCODE_LCTRL])*3;
	if(camLast != cam || CameraRotHorizontalLast != CameraRotHorizontal || CameraRotVerticalLast != CameraRotVertical || debug){
		reRenderScene = 1;
		camLast = cam;
    	CameraRotHorizontalLast = CameraRotHorizontal;
		CameraRotVerticalLast = CameraRotVertical;
	}
		
	//Fill Blocks
	if(keyboard[SDL_SCANCODE_F]){
		int i = int(int(cam.x/blockSize) + (int(cam.y/blockSize) * GridWidth) + (int(cam.z/blockSize) *GridWidth*GridHeight));
		if(i >= 0 && i < GridWidth *GridHeight *GridDepth)
		Grid[i] = 1;
		reRenderScene = 1 ;
	}
	//Change Lighting
	if(keyboard[SDL_SCANCODE_G]){
		reRenderScene = 1;
		lightsource1.pos = cam;
	}
	
	for(int x = 0; x < GridWidth; x++)
		for(int y = 0; y < GridHeight; y++)
			for(int z = 0; z < GridDepth; z++){
				if (Grid [x+ y*GridWidth + z*GridWidth *GridHeight] > 0){
					if(y-1 > 0){
						if (Grid [x+ (y-1)*GridWidth + z*GridWidth *GridHeight] == 0){
							Grid [x+ (y-1)*GridWidth + z*GridWidth *GridHeight] = Grid [x+ y*GridWidth + z*GridWidth *GridHeight];
							Grid [x+ y*GridWidth + z*GridWidth *GridHeight] = 0;
						}
					}
				}
			}
}

void PerPixel(int x,int y){
//	return;
#if PixelIterator == 2
	if (pixelCheck[x + y * SurfaceWidth])
		return;
#endif

	float u = (float)x/surface->w;
	float v = (float)y/surface->h;
	u = (u*2 - 1)*0.6;
	v = (v*2 - 1)*0.6*SCREEN_RATIO;
	
//	float magnitude = std::sqrt(u * u + v * v);
//	cout << magnitude << endl;
	//u *= magnitude;
	//v *= magnitude;
	
	float depthBuffer = 100000;
	
	//Render cubes
	float amt =  (resolution/5);
	
	Ray r;
	r.pos = cam;
	r.dir = {sinRotH * cosRotV * amt + sinRotH90 * u * amt + cosRotV90 * sinRotH * v * amt,
			sinRotV * amt + sinRotV90 * v * amt,
			cosRotH * cosRotV * amt + cosRotH90 * u * amt + cosRotV90 * cosRotH * v * amt};

	RayCastBlock(r, blockSize, viewDist);
	if(rayCollided){
		float dist = rayHitDistance*blockSize;
		r.pos = r.pos + (r.dir * dist);
		depthBuffer = dist;
		
		//albedo
		vec3f color = {0, 0, 0};
		if(rayHitBlockId == 1)
			color = {1, 0, 0};
		else if(rayHitBlockId == 2)
			color = {0, 1, 0};
		else if(rayHitBlockId == 3)
			color = {0, 0, 1};
		else if(rayHitBlockId == 4)
			color = {1, 1, 0};
		else if(rayHitBlockId == 6)
			color = {0, 0, 0};
		else
			color = {0, 1, 1};
		
		//normal
		vec3f normal = {0, 0, 0};
		if(rayHitBlockFace == Right)
			normal.x = 1;
		if(rayHitBlockFace == Left)
			normal.x = -1;
		else if(rayHitBlockFace == Up)
			normal.y = 1;
		else if(rayHitBlockFace == Down)
			normal.y = -1;
		else if(rayHitBlockFace == Front)
			normal.z = 1;
		else if(rayHitBlockFace == Back)
			normal.z = -1;
		normal.normalize();
		
		
		
		//Reflections
		if(rayHitBlockId == 6 && bReflection){
			r.dir = r.dir - normal*2.0f*(DotProduct(r.dir, normal));
			r.dir.normalize();
			RayCastBlock(r, blockSize, viewDist/3);
			if(rayCollided){
				vec3f color2;
				if(rayHitBlockId == 1)
					color2 = {1, 0, 0};
				else if(rayHitBlockId == 2)
					color2 = {0, 1, 0};
				else if(rayHitBlockId == 3)
					color2 = {0, 0, 1};
				else if(rayHitBlockId == 4)
					color2 = {1, 1, 0};
				else if(rayHitBlockId == 6)
					color2 = {0, 0, 0};
				else
					color2 = {0, 1, 1};
				
				
				color = Lerp(color, color2, 0.2);
			}
			else{
				color = Lerp(color, skyColor, 0.2);
			}
		}
		
		
		//lighting
		//r.pos = r.pos + (r.dir * (RayHitDistance*BlockSize));
		if(rayHitBlockId != 6){
			r.dir = lightsource1.pos - r.pos;
			r.dir.normalize();
			float light = max(DotProduct(normal, r.dir), 0.0f);
			if(bShadow){
				if(light < 0.4f)
					color = Lerp(color, shadowColor, shade);
				else {
					RayCastBlock(r, blockSize, min(viewDist, Distance(r.pos, lightsource1.pos)));
					if(rayCollided){
						color = Lerp(color, shadowColor, shade);
					}
					else{
						color = Lerp(color, lightColor*light, light*shine);
					}
				}
			}
			else{
				if(light < 0.4f)
					color = Lerp(color, shadowColor, shade);
				else 
					color = Lerp(color, lightColor*light, light*shine);
				//	light = 0.4f;
			}
		}
		
		
		//Fog effect
		float depth = 0;
		if (dist > fogStart)
			depth = ((dist - fogStart)/viewDist);
		color = Lerp(color, skyColor, depth);
		
		//Rendering
		Uint8 r = color.x*255, g = color.y*255, b = color.z*255, a = 255;
		Uint32 c = 0x000000ff | (r << 24) | (g << 16) | (b << 8) | (a);
		pixels[(surface->h - y - 1)*surface->w + x] = c;
		buffer[n] += 1;
		
	}

	//Rendering Sun
	vec3f pos = lightsource1.pos;
	vec3f ray = cam - pos;
 	vec3f rayDir = {sinRotH * cosRotV * amt + sinRotH90 * u * amt + cosRotV90 * sinRotH * v * amt,
			sinRotV * amt + sinRotV90 * v * amt,
			cosRotH * cosRotV * amt + cosRotH90 * u * amt + cosRotV90 * cosRotH * v * amt};
	float radius = 10;
	float a = DotProduct(rayDir, rayDir);
	float b = 2*DotProduct(ray, rayDir);
	float c = DotProduct(ray, ray) - (radius * radius);
	
	float D = (b * b) - (4 * a * c);
	if(D >= 0){
		float t = (-b - sqrt(D))/(2*a);
		if (t < 0 || t > depthBuffer)
			return;
		//vec3f hitPoint = ray + (rayDir * t);
//		cout <<"Cam:"<< (cam.x) << "," << (cam.y) <<"," <<(cam.z) << endl; BNJMIKUH TBNUJHY7 
//		cout <<"HP:" << (hitPoint.x) << "," << (hitPoint.y) <<"," <<(hitPoint.z) << endl;
//		SDL_Delay(100);
		//vec3f normal = hitPoint;
		//normal.normalize();
		//vec3f lightDir = {-1 , -1 , -1};
		//lightDir = sun;
		//lightDir.normalize();
		//float light = max(DotProduct(normal, ZeroVec3f-lightDir), 0.0f);
		vec3f color2 = {1, 1, 0.7};
		//color2 = color2;
		//float depth = (t/viewDist)*0.9;
		//color2.x = max(color2.x, depth);
		//color2.y = max(color2.y, depth);
		//color2.z = max(color2.z, depth);
//		color2 = (normal+1.0f)/2;-
//		cout << light << endl;
//		cout << "(" << color.x << ", " << color.y << ", " << color.z << ")" << endl;
//		SDL_Delay(0);
		Uint8 r = color2.x*255, g = color2.y*255, b = color2.z*255, a = 255;
		Uint32 c = 0x000000ff | (r << 24) | (g << 16) | (b << 8) | (a);
		pixels[(surface->h - y - 1)*surface->w + x] = c;
	}
}

void PerPixelThreaded(int x,int y, int id){
//	return;
	//Unpack Data
	//int NumThreads = data[0];
	//int SurfaceWidth = data[1];
	//int SurfaceHeight = data[2];
	//float ScreenRatio = data[3];
	//vec3f Cam = {data[4], data[5], data[6]};
	//float SinRotH = data[7];
//	float CosRotH = data[8];
//	float SinRotV = data[9];
//	float CosRotV = data[10];
//	float SinRotH90 = data[11];
//	float CosRotH90 = data[12];
//	float SinRotV90 = data[13];
//	float CosRotV90 = data[14];
//	float BlockSize = data[15];
//	float ViewDist = data[16];
//	bool BReflection = data[17];
//	vec3f SkyColor = {data[18], data[19], data[20]};
//	Ray LightSource = {data[21], data[22], data[23]};
//	bool BShadow = data[24];
//	vec3f ShadowColor = {data[25], data[26], data[27]};
//	float Shade = data[28];
//	vec3f LightColor = {data[29], data[30], data[31]};
//	float Shine = data[32];
//	float FogStart = data[33];

#if PixelIterator == 2
	if (pixelCheck[x + y * SurfaceWidth])
		return;
#endif

	float u = (float)x/surface->w;
	float v = (float)y/surface->h;
	u = (u*2 - 1)*0.6;
	v = (v*2 - 1)*0.6*SCREEN_RATIO;
//	cout << ScreenRatio << endl;
//			cin.get();

//	float magnitude = std::sqrt(u * u + v * v);
//	cout << magnitude << endl;
	//u *= magnitude;
	//v *= magnitude;

	float depthBuffer = 100000;

	//Render cubes
	float amt =  (resolution/5);

	Ray r;
	r.pos = cam;
	r.dir = {sinRotH * cosRotV * amt + sinRotH90 * u * amt + cosRotV90 * sinRotH * v * amt,
			sinRotV * amt + sinRotV90 * v * amt,
			cosRotH * cosRotV * amt + cosRotH90 * u * amt + cosRotV90 * cosRotH * v * amt};

	RayCastBlockThreaded(r, blockSize, viewDist, id);
	if(RayCollided[id]){
		float dist = RayHitDistance[id]*blockSize;
		r.pos = r.pos + (r.dir * dist);
		depthBuffer = dist;

		//albedo
		vec3f color = {0, 0, 0};
		if(RayHitBlockId[id] == 1)
			color = {1, 0, 0};
		else if(RayHitBlockId[id] == 2)
			color = {0, 1, 0};
		else if(RayHitBlockId[id] == 3)
			color = {0, 0, 1};
		else if(RayHitBlockId[id] == 4)
			color = {1, 1, 0};
		else if(RayHitBlockId[id] == 6)
			color = {0, 0, 0};
		else
			color = {0, 1, 1};

		//normal
		vec3f normal = {0, 0, 0};
		if(RayHitBlockFace[id] == Right)
			normal.x = 1;
		else if(RayHitBlockFace[id] == Left)
			normal.x = -1;
		else if(RayHitBlockFace[id] == Up)
			normal.y = 1;
		else if(RayHitBlockFace[id] == Down)
			normal.y = -1;
		else if(RayHitBlockFace[id] == Front)
			normal.z = 1;
		else if(RayHitBlockFace[id] == Back)
			normal.z = -1;
		normal.normalize();



		//Reflections
		if(RayHitBlockId[id] == 6 && bReflection){
			r.dir = r.dir - normal*2.0f*(DotProduct(r.dir, normal));
			r.dir.normalize();
			RayCastBlockThreaded(r, blockSize, viewDist/3, id);
			if(RayCollided[id]){
				vec3f color2;
				if(RayHitBlockId[id] == 1)
					color2 = {1, 0, 0};
				else if(RayHitBlockId[id] == 2)
					color2 = {0, 1, 0};
				else if(RayHitBlockId[id] == 3)
					color2 = {0, 0, 1};
				else if(RayHitBlockId[id] == 4)
					color2 = {1, 1, 0};
				else if(RayHitBlockId[id] == 6)
					color2 = {0, 0, 0};
				else
					color2 = {0, 1, 1};


				color = Lerp(color, color2, 0.2);
			}
			else{
				color = Lerp(color, skyColor, 0.2);
			}
		}


		//lighting
		//r.pos = r.pos + (r.dir * (RayHitDistance*BlockSize));
		if(RayHitBlockId[id] != 6){
			r.dir = lightsource1.pos - r.pos;
			r.dir.normalize();
			float light = max(DotProduct(normal, r.dir), 0.0f);
			if(bShadow){
				if(light < 0.4f)
					color = Lerp(color, shadowColor, shade);
				else {
					RayCastBlockThreaded(r, blockSize, min(viewDist, Distance(r.pos, lightsource1.pos)), id);
					if(RayCollided[id]){
						color = Lerp(color, shadowColor, shade);
					}
					else{
						color = Lerp(color, lightColor*light, light*shine);
					}
				}
			}
			else{
				if(light < 0.4f)
					color = Lerp(color, shadowColor, shade);
				else
					color = Lerp(color, lightColor*light, light*shine);
				//	light = 0.4f;
			}
		}


		//Fog effect
		float depth = 0;
		if (dist > fogStart)
			depth = ((dist - fogStart)/viewDist);
		color = Lerp(color, skyColor, depth);

		//Rendering
		Uint8 r = color.x*255, g = color.y*255, b = color.z*255, a = 255;
		Uint32 c = 0x000000ff | (r << 24) | (g << 16) | (b << 8) | (a);
		pixels[(surface->h - y - 1)*surface->w + x] = c;
		buffer[n] += 1;

	}

	//Rendering Sun
	vec3f pos = lightsource1.pos;
	vec3f ray = cam - pos;
	vec3f rayDir = {sinRotH * cosRotV * amt + sinRotH90 * u * amt + cosRotV90 * sinRotH * v * amt,
			sinRotV * amt + sinRotV90 * v * amt,
			cosRotH * cosRotV * amt + cosRotH90 * u * amt + cosRotV90 * cosRotH * v * amt};
	float radius = 10;
	float a = DotProduct(rayDir, rayDir);
	float b = 2*DotProduct(ray, rayDir);
	float c = DotProduct(ray, ray) - (radius * radius);

	float D = (b * b) - (4 * a * c);
	if(D >= 0){
		float t = (-b - sqrt(D))/(2*a);
		if (t < 0 || t > depthBuffer)
			return;
		//vec3f hitPoint = ray + (rayDir * t);
//		cout <<"Cam:"<< (cam.x) << "," << (cam.y) <<"," <<(cam.z) << endl; BNJMIKUH TBNUJHY7
//		cout <<"HP:" << (hitPoint.x) << "," << (hitPoint.y) <<"," <<(hitPoint.z) << endl;
//		SDL_Delay(100);
		//vec3f normal = hitPoint;
		//normal.normalize();
		//vec3f lightDir = {-1 , -1 , -1};
		//lightDir = sun;
		//lightDir.normalize();
		//float light = max(DotProduct(normal, ZeroVec3f-lightDir), 0.0f);
		vec3f color2 = {1, 1, 0.7};
		//color2 = color2;
		//float depth = (t/viewDist)*0.9;
		//color2.x = max(color2.x, depth);
		//color2.y = max(color2.y, depth);
		//color2.z = max(color2.z, depth);
//		color2 = (normal+1.0f)/2;-
//		cout << light << endl;
//		cout << "(" << color.x << ", " << color.y << ", " << color.z << ")" << endl;
//		SDL_Delay(0);
		Uint8 r = color2.x*255, g = color2.y*255, b = color2.z*255, a = 255;
		Uint32 c = 0x000000ff | (r << 24) | (g << 16) | (b << 8) | (a);
		pixels[(surface->h - y - 1)*surface->w + x] = c;
	}
}

void RenderGame(){
	if(!reRenderScene)
		return;
	//Sky 
	SDL_SetRenderDrawColor(renderer, skyColor.x*255, skyColor.y*255, skyColor.z*255, 255);
    SDL_RenderClear(renderer);
	
	//Backend
    SDL_LockSurface(surface);
	SDL_memset(pixels, 0, surface->h * surface->pitch);
	SDL_UnlockSurface(surface);
    
    //Pre rendering calculations
	sinRotH = sin(CameraRotHorizontal/57.29);
	cosRotH = cos(CameraRotHorizontal/57.29);
	sinRotV = sin(CameraRotVertical/57.29);
	cosRotV = cos(CameraRotVertical/57.29);
	sinRotH90 = sin((CameraRotHorizontal+90)/57.29);
	cosRotH90 = cos((CameraRotHorizontal+90)/57.29);
	sinRotV90 = sin((CameraRotVertical+90)/57.29);
	cosRotV90 = cos((CameraRotVertical+90)/57.29);
	
	//Rendering API
	#if PixelIterator == 1
	//Last Buffer Pixel Indexing
		//Nexted pixel iterations and buffer checks 
		for(int i = 0; i < bufferSize; i++){
			n = i;
			if (buffer [i] > 0){
				buffer [i] = 0;
				for(int j = 0; j < bufferRes; j++){
					int x = (i)%(surface->w/bufferRes)*bufferRes +j;
					int y = floor((float)(i)/(surface->w/bufferRes));
					PerPixel(x, y);
				}
				if(i > 0){
					if(buffer[i-1] < 1){
						buffer [i-1] = 0;
						for(int j = 0; j < bufferRes; j++){
							int x = (i-1)%(surface->w/bufferRes)*bufferRes +j;
							int y = floor((float)(i-1)/(surface->w/bufferRes));
							PerPixel(x, y);
						}
					}
				}
			}
			else{
				buffer [i] = 0;
				int x = (i)%(surface->w/bufferRes)*bufferRes;
				int y = floor((float)(i)/(surface->w/bufferRes));
				PerPixel(x, y);	
				if (buffer [i] > 0){
					for(int j = 1; j < bufferRes; j++){
						int x = (i)%(surface->w/bufferRes)*bufferRes +j;
						int y = floor((float)(i)/(surface->w/bufferRes));
						PerPixel(x, y);
					}
					if(i > 0){
						if(buffer[i-1] < 1){
							buffer [i-1] = 0;
							for(int j = 0; j < bufferRes; j++){
								int x = (i-1)%(surface->w/bufferRes)*bufferRes +j;
								int y = floor((float)(i-1)/(surface->w/bufferRes));
								PerPixel(x, y);
							}
						}
					}
				}
			}
		}
	#endif
	#if PixelIterator == 0 
	//Default All Pixel Indexing
		//Pixel Iterations
		{
		//Timer timer;
		//int viewX;
		int viewX = 0;
		for (int viewY = 0; viewY < SURFACE_HEIGHT; ++viewY){
			for (viewX = 0; viewX < SURFACE_WIDTH; ++viewX){
				PerPixel(viewX, viewY);
				//m_futures.push_back(std::async(std::launch::async, PerPixel, viewX, viewY));
			}
		}
		//m_futures.clear();
		}
		
		
		#endif
		#if PixelIterator == 3
		thread threads[numThreads];
		for (int i = 0; i < numThreads; ++i) {
    		threads[i] = std::thread(RenderHalfScreen, i);
		}
		for (int i = 0; i < numThreads; ++i) {
	        threads[i].join();
	    }

	#endif
	#if PixelIterator == 2 
	//Skip Pixel Indexing
		//Clear pixel checked buffer
		for (viewY = 0; viewY < surface->h; viewY++){
			for (viewX = 0; viewX < surface->w; viewX++){
				pixelCheck[int(viewX + viewY * surface->w)] = 0;
			}
		}
		//Pixel iterations
		for (viewY = 1; viewY < surface->h; viewY+=3){
			for (viewX = 1; viewX < surface->w; viewX+=3){
				PerPixel(viewX, viewY);
				if(Collided ){
					for(int dy = -2; dy < 3; dy++)
					for(int dx = -2; dx < 3; dx++){
						if(!(dx == 0 && dy == 0) && (viewX+dx < surface->w && viewX+dx > 0) && (viewY+dy < surface->h && viewY+dy > 0))
							PerPixel(viewX+dx, viewY+dy);
					}
				}
			}
		}
	#endif
		#if PixelIterator == 4
		//thread threads[numThreads];
		for (int i = 0; i < numThreads; ++i) {
			m_futures.push_back(std::async(std::launch::async, RenderHalfScreen, i));
		}
		m_futures.clear();
//		for (int i = 0; i < numThreads; ++i) {
//	        threads[i].join();
//	    }
		
	#endif	
		#if PixelIterator == 5
		thread t1 = std::thread(RenderHalfScreen, 1);
		RenderHalfScreen(0);
		t1.join();
//		for (int i = 0; i < numThreads; ++i) {
//			t1 = t1RenderHalfScreen, i));
//		}
//		m_futures.clear();
//		for (int i = 0; i < numThreads; ++i) {
//	        threads[i].join();
//	    }

	#endif
    
    //Display
    texture =  SDL_CreateTextureFromSurface(renderer,surface);
    SDL_RenderCopy(renderer, texture, NULL, &ScreenDim);
    SDL_RenderPresent(renderer);
    reRenderScene = 0;
}

void Quit(){
	SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
}

void GenerateDefaultWorld(){
	//air
	for(int i = 0; i < GridWidth *GridHeight *GridDepth; i++){
		if (Random(0,50) == 0)
			Grid [i] = Random(0,10);
		else
			Grid [i] = 0;
	}
	//grass
	for(int x = 0; x < GridWidth; x++)
		for(int z = 0; z < GridDepth; z++){
			Grid [x+z*GridWidth *GridHeight] = 2;
	}
}

void GetGridIndexAt(float x, float y, float z){
	blockIndex = floor(x/blockSize) + floor(y/blockSize)*GridWidth + floor(z/blockSize)*GridWidth*GridHeight;
	blockSelected = Grid[blockIndex];
}

void PlaceBlockAt(int Block,int x, int y, int z){
	GetGridIndexAt(x*blockSize, y*blockSize, z*blockSize);
	Grid[blockIndex] = Block;
}

void CheckCollisionAt(int x, int y, int z){
	if ((x >= 0 && x < GridWidth*blockSize) && (y >= 0 && y < GridHeight*blockSize) && (z>= 0 && z < GridDepth*blockSize)){
		GetGridIndexAt(x,y,z);
		if(blockSelected > 0)
			Collided = 1;
	}
}
