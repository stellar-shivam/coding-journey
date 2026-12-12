#include "vector.h"
#include<vector>
using namespace std;

uint8_t ***rayCastWorld;
int rayCastWorldWidth, rayCastWorldHeight, rayCastWorldDepth;

enum BlockFaces{
	None, Right, Left, Up, Down, Front, Back
};

float rayHitDistance;
bool rayCollided;
unsigned short int rayHitBlockFace;
vec3i rayHitBlockIndex;
short int rayHitBlockId;

float yBx, zBx, xBy, zBy, xBz, yBz;
vec3f unitStepSize, step, rayLength;
int nskip = 1;

struct Ray{
	vec3f pos;
	vec3f dir;
};

void RayCastBlock(Ray ray, int BlockSize, float maxDist, bool truncated){
	rayHitDistance = 0;
	rayCollided = false;
	yBx = ray.dir.y/ray.dir.x,
	zBx = ray.dir.z/ray.dir.x,
	xBy = ray.dir.x/ray.dir.y,
	zBy = ray.dir.z/ray.dir.y,
	xBz = ray.dir.x/ray.dir.z,
	yBz = ray.dir.y/ray.dir.z;
	unitStepSize.x = sqrt( 1 + yBx*yBx + zBx*zBx);
	unitStepSize.y = sqrt( 1 + xBy*xBy + zBy*zBy);
	unitStepSize.z = sqrt( 1 + xBz*xBz + yBz*yBz);

	if (!truncated){
		ray.pos.x /= (float)BlockSize;
		ray.pos.y /= (float)BlockSize;
		ray.pos.z /= (float)BlockSize;
	}
	rayHitBlockIndex.x = ray.pos.x;
	rayHitBlockIndex.y = ray.pos.y;
	rayHitBlockIndex.z = ray.pos.z;
	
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
	
	maxDist /= BlockSize;
	while(rayHitDistance < maxDist && !rayCollided){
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
		
		
		//cout <<  rayCastWorldWidth << endl;
		if((rayHitBlockIndex.x*nskip >= 0 && rayHitBlockIndex.x*nskip < rayCastWorldWidth) && (rayHitBlockIndex.y*nskip >= 0 && rayHitBlockIndex.y*nskip < rayCastWorldHeight) && (rayHitBlockIndex.z*nskip >= 0 && rayHitBlockIndex.z*nskip < rayCastWorldDepth)){
			rayHitBlockId = rayCastWorld[rayHitBlockIndex.x*nskip][rayHitBlockIndex.y*nskip][rayHitBlockIndex.z*nskip];
			if(rayHitBlockId > 0)
				rayCollided = true;
		}
	}
}

void RayCastInitWorld(uint8_t ***nWorld, int nWorldWidth, int nWorldHeight, int nWorldDepth){
	rayCastWorld = nWorld;
	rayCastWorldWidth = nWorldWidth;
	rayCastWorldHeight = nWorldHeight;
	rayCastWorldDepth = nWorldDepth;
}
