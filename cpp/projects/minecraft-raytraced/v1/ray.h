#include "vector.h"
#include<vector>
using namespace std;

int* RayCastWorld;
int *rayCastWorld;
int *RayCastWorldWidth, *RayCastWorldHeight, *RayCastWorldDepth;
int rayCastWorldWidth, rayCastWorldHeight, rayCastWorldDepth;

enum BlockFaces{
	None, Right, Left, Up, Down, Front, Back
};

float *RayHitDistance;
bool *RayCollided;
int *RayHitBlockFace;
vec3i *RayHitBlockIndex;
int *RayHitBlockId;

float rayHitDistance;
bool rayCollided;
int rayHitBlockFace;
vec3i rayHitBlockIndex;
int rayHitBlockId;

struct Ray{
	vec3f pos;
	vec3f dir;
};

struct RayCastResult{
	float rayHitDistance;
	bool rayCollided;
	int rayHitBlockFace;
	vec3i rayHitBlockIndex;
	int rayHitBlockId;
};

void RayCastBlock(Ray &ray, int BlockSize, float maxDist){
	rayHitDistance = 0;
	rayCollided = false;
	vec3f unitStepSize, step, rayLength;
	unitStepSize.x = sqrt( 1 + (ray.dir.y/ray.dir.x)*(ray.dir.y/ray.dir.x) + (ray.dir.z/ray.dir.x)*(ray.dir.z/ray.dir.x));
	unitStepSize.y = sqrt( 1 + (ray.dir.x/ray.dir.y)*(ray.dir.x/ray.dir.y) + (ray.dir.z/ray.dir.y)*(ray.dir.z/ray.dir.y));
	unitStepSize.z = sqrt( 1 + (ray.dir.x/ray.dir.z)*(ray.dir.x/ray.dir.z) + (ray.dir.y/ray.dir.z)*(ray.dir.y/ray.dir.z));

	rayHitBlockIndex.x = ray.pos.x/BlockSize;
	rayHitBlockIndex.y = ray.pos.y/BlockSize;
	rayHitBlockIndex.z = ray.pos.z/BlockSize;
	ray.pos.x /= (float)BlockSize;
	ray.pos.y /= (float)BlockSize;
	ray.pos.z /= (float)BlockSize;
	if(ray.dir.x < 0){
		step.x = -1;
		rayLength.x = (ray.pos.x - rayHitBlockIndex.x) * unitStepSize.x;
	}
	else{
		step.x = 1;
		rayLength.x = (rayHitBlockIndex.x + 1 - ray.pos.x) * unitStepSize.x;
	}

	if(ray.dir.y < 0){
		step.y = -1;
		rayLength.y = (ray.pos.y - rayHitBlockIndex.y) * unitStepSize.y;
	}
	else{
		step.y = 1;
		rayLength.y = (rayHitBlockIndex.y + 1 - ray.pos.y) * unitStepSize.y;
	}

	if(ray.dir.z < 0){
		step.z = -1;
		rayLength.z = (ray.pos.z - rayHitBlockIndex.z) * unitStepSize.z;
	}
	else{
		step.z = 1;
		rayLength.z = (rayHitBlockIndex.z + 1 - ray.pos.z) * unitStepSize.z;
	}
	while(rayHitDistance < maxDist/BlockSize && !rayCollided){
		if(rayLength.x < rayLength.y && rayLength.x < rayLength.z){
			rayHitBlockIndex.x += step.x;
			rayHitDistance = rayLength.x;
			rayLength.x += unitStepSize.x;
			if(step.x > 0)
				rayHitBlockFace = Left;
			else
				rayHitBlockFace = Right;
		}
		else if(rayLength.y < rayLength.x && rayLength.y < rayLength.z){
			rayHitBlockIndex.y += step.y;
			rayHitDistance = rayLength.y;
			rayLength.y += unitStepSize.y;
			if(step.y > 0)
				rayHitBlockFace = Down;
			else
				rayHitBlockFace = Up;
		}
		else{
			rayHitBlockIndex.z += step.z;
			rayHitDistance = rayLength.z;
			rayLength.z += unitStepSize.z;
			if(step.z > 0)
				rayHitBlockFace = Back;
			else
				rayHitBlockFace = Front;
		}
		if((rayHitBlockIndex.x >= 0 && rayHitBlockIndex.x < rayCastWorldWidth) && (rayHitBlockIndex.y >= 0 && rayHitBlockIndex.y < rayCastWorldHeight) && (rayHitBlockIndex.z >= 0 && rayHitBlockIndex.z < rayCastWorldDepth)){
//			std::cout << RayCastWorld[RayHitBlockIndex.x + RayHitBlockIndex.y*RayCastWorldWidth + RayHitBlockIndex.z*RayCastWorldWidth*RayCastWorldHeight] << std::endl;
			rayHitBlockId = rayCastWorld[rayHitBlockIndex.x + rayHitBlockIndex.y*rayCastWorldWidth + rayHitBlockIndex.z*rayCastWorldWidth*rayCastWorldHeight];
			if(rayHitBlockId > 0){
				rayCollided = true;
			}

		}
	}

	ray.pos.x *= (float)BlockSize;
	ray.pos.y *= (float)BlockSize;
	ray.pos.z *= (float)BlockSize;
}

RayCastResult RayCastBlockReturn(Ray &ray, int BlockSize, float maxDist){
	RayCastResult r;
	r.rayHitDistance = 0;
	r.rayCollided = false;
	vec3f unitStepSize, step, rayLength;
	unitStepSize.x = sqrt( 1 + (ray.dir.y/ray.dir.x)*(ray.dir.y/ray.dir.x) + (ray.dir.z/ray.dir.x)*(ray.dir.z/ray.dir.x));
	unitStepSize.y = sqrt( 1 + (ray.dir.x/ray.dir.y)*(ray.dir.x/ray.dir.y) + (ray.dir.z/ray.dir.y)*(ray.dir.z/ray.dir.y));
	unitStepSize.z = sqrt( 1 + (ray.dir.x/ray.dir.z)*(ray.dir.x/ray.dir.z) + (ray.dir.y/ray.dir.z)*(ray.dir.y/ray.dir.z));

	r.rayHitBlockIndex.x = ray.pos.x/BlockSize;
	r.rayHitBlockIndex.y = ray.pos.y/BlockSize;
	r.rayHitBlockIndex.z = ray.pos.z/BlockSize;
	ray.pos.x /= (float)BlockSize;
	ray.pos.y /= (float)BlockSize;
	ray.pos.z /= (float)BlockSize;
	if(ray.dir.x < 0){
		step.x = -1;
		rayLength.x = (ray.pos.x - r.rayHitBlockIndex.x) * unitStepSize.x;
	}
	else{
		step.x = 1;
		rayLength.x = (r.rayHitBlockIndex.x + 1 - ray.pos.x) * unitStepSize.x;
	}

	if(ray.dir.y < 0){
		step.y = -1;
		rayLength.y = (ray.pos.y - r.rayHitBlockIndex.y) * unitStepSize.y;
	}
	else{
		step.y = 1;
		rayLength.y = (r.rayHitBlockIndex.y + 1 - ray.pos.y) * unitStepSize.y;
	}

	if(ray.dir.z < 0){
		step.z = -1;
		rayLength.z = (ray.pos.z - r.rayHitBlockIndex.z) * unitStepSize.z;
	}
	else{
		step.z = 1;
		rayLength.z = (r.rayHitBlockIndex.z + 1 - ray.pos.z) * unitStepSize.z;
	}
	while(r.rayHitDistance < maxDist/BlockSize && !r.rayCollided){
		if(rayLength.x < rayLength.y && rayLength.x < rayLength.z){
			r.rayHitBlockIndex.x += step.x;
			r.rayHitDistance = rayLength.x;
			rayLength.x += unitStepSize.x;
			if(step.x > 0)
				r.rayHitBlockFace = Left;
			else
				r.rayHitBlockFace = Right;
		}
		else if(rayLength.y < rayLength.x && rayLength.y < rayLength.z){
			r.rayHitBlockIndex.y += step.y;
			r.rayHitDistance = rayLength.y;
			rayLength.y += unitStepSize.y;
			if(step.y > 0)
				r.rayHitBlockFace = Down;
			else
				r.rayHitBlockFace = Up;
		}
		else{
			r.rayHitBlockIndex.z += step.z;
			r.rayHitDistance = rayLength.z;
			rayLength.z += unitStepSize.z;
			if(step.z > 0)
				r.rayHitBlockFace = Back;
			else
				r.rayHitBlockFace = Front;
		}
		if((r.rayHitBlockIndex.x >= 0 && r.rayHitBlockIndex.x < rayCastWorldWidth) && (r.rayHitBlockIndex.y >= 0 && r.rayHitBlockIndex.y < rayCastWorldHeight) && (r.rayHitBlockIndex.z >= 0 && r.rayHitBlockIndex.z < rayCastWorldDepth)){
//			std::cout << RayCastWorld[RayHitBlockIndex.x + RayHitBlockIndex.y*RayCastWorldWidth + RayHitBlockIndex.z*RayCastWorldWidth*RayCastWorldHeight] << std::endl;
			r.rayHitBlockId = rayCastWorld[r.rayHitBlockIndex.x + r.rayHitBlockIndex.y*rayCastWorldWidth + r.rayHitBlockIndex.z*rayCastWorldWidth*rayCastWorldHeight];
			if(r.rayHitBlockId > 0){
				r.rayCollided = true;
			}

		}
	}

	ray.pos.x *= (float)BlockSize;
	ray.pos.y *= (float)BlockSize;
	ray.pos.z *= (float)BlockSize;
}

void RayCastBlockThreaded(Ray &ray, int BlockSize, float maxDist, int id){
	
	RayHitDistance[id] = 0;
	RayCollided[id] = false;
	vec3f unitStepSize, step, rayLength;
	unitStepSize.x = sqrt( 1 + (ray.dir.y/ray.dir.x)*(ray.dir.y/ray.dir.x) + (ray.dir.z/ray.dir.x)*(ray.dir.z/ray.dir.x));
	unitStepSize.y = sqrt( 1 + (ray.dir.x/ray.dir.y)*(ray.dir.x/ray.dir.y) + (ray.dir.z/ray.dir.y)*(ray.dir.z/ray.dir.y));
	unitStepSize.z = sqrt( 1 + (ray.dir.x/ray.dir.z)*(ray.dir.x/ray.dir.z) + (ray.dir.y/ray.dir.z)*(ray.dir.y/ray.dir.z));
	
	RayHitBlockIndex[id].x = ray.pos.x/BlockSize;
	RayHitBlockIndex[id].y = ray.pos.y/BlockSize;
	RayHitBlockIndex[id].z = ray.pos.z/BlockSize;
	ray.pos.x /= (float)BlockSize;
	ray.pos.y /= (float)BlockSize;
	ray.pos.z /= (float)BlockSize;
	if(ray.dir.x < 0){
		step.x = -1;
		rayLength.x = (ray.pos.x - RayHitBlockIndex[id].x) * unitStepSize.x;
	}
	else{
		step.x = 1;
		rayLength.x = (RayHitBlockIndex[id].x + 1 - ray.pos.x) * unitStepSize.x;
	}
	
	if(ray.dir.y < 0){
		step.y = -1;
		rayLength.y = (ray.pos.y - RayHitBlockIndex[id].y) * unitStepSize.y;
	}
	else{
		step.y = 1;
		rayLength.y = (RayHitBlockIndex[id].y + 1 - ray.pos.y) * unitStepSize.y;
	}
	
	if(ray.dir.z < 0){
		step.z = -1;
		rayLength.z = (ray.pos.z - RayHitBlockIndex[id].z) * unitStepSize.z;
	}
	else{
		step.z = 1;
		rayLength.z = (RayHitBlockIndex[id].z + 1 - ray.pos.z) * unitStepSize.z;
	}
	while(RayHitDistance[id] < maxDist/BlockSize && !RayCollided[id]){
		if(rayLength.x < rayLength.y && rayLength.x < rayLength.z){
			RayHitBlockIndex[id].x += step.x;
			RayHitDistance[id] = rayLength.x;
			rayLength.x += unitStepSize.x;
			if(step.x > 0)
				RayHitBlockFace[id] = Left;
			else
				RayHitBlockFace[id] = Right;
		}
		else if(rayLength.y < rayLength.x && rayLength.y < rayLength.z){
			RayHitBlockIndex[id].y += step.y;
			RayHitDistance[id] = rayLength.y;
			rayLength.y += unitStepSize.y;
			if(step.y > 0)
				RayHitBlockFace[id] = Down;
			else
				RayHitBlockFace[id] = Up;
		}
		else{
			RayHitBlockIndex[id].z += step.z;
			RayHitDistance[id] = rayLength.z;
			rayLength.z += unitStepSize.z;
			if(step.z > 0)
				RayHitBlockFace[id] = Back;
			else
				RayHitBlockFace[id] = Front;
		}
		if((RayHitBlockIndex[id].x >= 0 && RayHitBlockIndex[id].x < RayCastWorldWidth[id]) && (RayHitBlockIndex[id].y >= 0 && RayHitBlockIndex[id].y < RayCastWorldHeight[id]) && (RayHitBlockIndex[id].z >= 0 && RayHitBlockIndex[id].z < RayCastWorldDepth[id])){
//			std::cout << RayCastWorld[RayHitBlockIndex.x + RayHitBlockIndex.y*RayCastWorldWidth + RayHitBlockIndex.z*RayCastWorldWidth*RayCastWorldHeight] << std::endl;
			RayHitBlockId[id] = RayCastWorld[RayHitBlockIndex[id].x + RayHitBlockIndex[id].y*RayCastWorldWidth[id] + RayHitBlockIndex[id].z*RayCastWorldWidth[id]*RayCastWorldHeight[id]];
			if(RayHitBlockId[id] > 0){
				RayCollided[id] = true;
			}
			
		}
	}
	
	ray.pos.x *= (float)BlockSize;
	ray.pos.y *= (float)BlockSize;
	ray.pos.z *= (float)BlockSize;
//	if(RayCollided){
//		ray.pos += ray.dir*RayHitDistance*BlockSize;
//	}
}

void RayCastInitWorld(int *nWorld, int nWorldWidth, int nWorldHeight, int nWorldDepth){
	rayCastWorld = nWorld;
	rayCastWorldWidth = nWorldWidth;
	rayCastWorldHeight = nWorldHeight;
	rayCastWorldDepth = nWorldDepth;
}

void RayCastInitWorldThreaded(int *nWorld, int nWorldWidth, int nWorldHeight, int nWorldDepth, int numThreads){
		RayCastWorld = nWorld;
		RayCastWorldWidth = new int[numThreads];
		RayCastWorldHeight = new int[numThreads];
		RayCastWorldDepth = new int[numThreads];
		RayHitDistance = new float[numThreads];
		RayCollided = new bool[numThreads];
		RayHitBlockFace = new int[numThreads];
		RayHitBlockIndex = new vec3i[numThreads];
		RayHitBlockId = new int[numThreads];
		
	for (int i = 0; i < numThreads; ++i){
		RayCastWorldWidth[i] = nWorldWidth;
		RayCastWorldHeight[i] = nWorldHeight;
		RayCastWorldDepth[i] = nWorldDepth;
		RayHitDistance[i] = 0;
		RayCollided[i] = 0;
		RayHitBlockFace[i] = None;
		RayHitBlockIndex[i] = {0, 0, 0};
		RayHitBlockId[i] = 0;
	}
}
