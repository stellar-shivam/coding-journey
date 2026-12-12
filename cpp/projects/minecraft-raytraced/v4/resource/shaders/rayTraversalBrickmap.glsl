#ifndef RAY_TRAVERSAL_BRICKMAP_GLSL
#define RAY_TRAVERSAL_BRICKMAP_GLSL
#include "ray.glsl"
#include "volume.glsl"
vec3 calculateNormal(vec3 p) { // The hit position should be on the surface of the cube
	p = fract(p) + 0.5;
	vec3 normal; 
	float maxComponent = max(abs(p.x), max(abs(p.y), abs(p.z))); 
	if (maxComponent == abs(p.x)) 
	{ normal = vec3(sign(p.x), 0.0, 0.0); } 
	else if (maxComponent == abs(p.y)) 
	{ normal = vec3(0.0, sign(p.y), 0.0); } 
	else 
	{ normal = vec3(0.0, 0.0, sign(p.z)); } 
	return normal; 
}

struct Brick {
	int fill;
	int locationIndex;
	int allBlock;
};

layout(std430, binding = 0) buffer SSBO0 {
    Brick bricks[];
};

struct PayLoad{
	float d;
	bool collision;
	int i;
	vec3 normal;
	int allBlock;
};

struct DDABundle{
	vec3 unitStep; 
	ivec3 walkdir;
	ivec3 map;
	int offsets;
	bool IsTraversingOnBase;
	vec3 normal;
	float distTraversed;
	float marchStep;
	int value;
	bool IsThisScanned;
	int allBlock;
};

layout(std430, binding = 1) buffer SSBO1 {
    int data[];
};

uniform int debug;
uniform int brickmapCapacity = 8;
uniform float view = 50;
uniform vec2 offsetWorld;
uniform vec3 brickmapSize, worldSize;
const vec3 right = vec3(1, 0, 0), left = vec3(-1, 0, 0);
const vec3 up = vec3(0, 1, 0), down = vec3(0, -1, 0);
const vec3 front = vec3(0, 0, 1), back = vec3(0, 0, -1);
float steps = 0;
bool ignoreWater = false;

void CheckMap(ivec3 map, out float march, out int offsets, out int allBlock){
	//Loop map
	if(false){
		if(map.x > 0) map.x %= int(brickmapSize.x);
		else map.x = (int(brickmapSize.x) - (abs(map.x) % int(brickmapSize.x)))-1;
		if(map.z > 0) map.z %= int(brickmapSize.z);
		else map.z = (int(brickmapSize.z) - (abs(map.z) % int(brickmapSize.z)))-1;
	}
	vec3 transoffset = vec3(offsetWorld.x, 0, offsetWorld.y);
	Volume brickmapBounds;
	brickmapBounds.minp = transoffset;
	brickmapBounds.maxp = brickmapSize -1 + transoffset;
	if(IntersectPointVolume(vec3(map), brickmapBounds)){
		
		int i =  int(map.z*brickmapSize.y*brickmapSize.x + map.y * brickmapSize.x + map.x);
		march = float(bricks[i].fill);
		offsets = bricks[i].locationIndex;
		allBlock = bricks[i].allBlock;
		if(allBlock == 2 && ignoreWater) march = 1;
	}
	else{
		march = 1;
	}
}

 void CheckData(int offsets, ivec3 loc, out float march, out int value){
	 Volume brickBounds;
	 brickBounds.minp = vec3(0);
	 brickBounds.maxp = vec3(brickmapCapacity - 1);
	 if(IntersectPointVolume(vec3(loc), brickBounds)){
		 int i = int(offsets + loc.z * brickmapCapacity * brickmapCapacity + loc.y * brickmapCapacity + loc.x);
		 value = data[i];
		 if(value == 0 || (value == 2 && ignoreWater)){
			 march = 1;
		 }
		 else{
			 march = 0;
		 }
	 }
	 else{
		 march = -1;
	 }
	 //if(value == 2 && debug == 7) march = 1;
	 //if(value == 2 && debug == 1) march = 1;
 }

void DDARayTraverse(Ray ray, float maxDist, out DDABundle db){
	vec3 walkCover;

	if(ray.dir.x < 0) walkCover.x = (ray.pos.x - db.map.x) * db.unitStep.x; else walkCover.x = (db.map.x + 1 - ray.pos.x) * db.unitStep.x;			
	if(ray.dir.y < 0) walkCover.y = (ray.pos.y - db.map.y) * db.unitStep.y; else walkCover.y = (db.map.y + 1 - ray.pos.y) * db.unitStep.y;
	if(ray.dir.z < 0) walkCover.z = (ray.pos.z - db.map.z) * db.unitStep.z; else walkCover.z = (db.map.z + 1 - ray.pos.z) * db.unitStep.z;

	db.distTraversed = 0;
	db.marchStep = 1;

    if( !db.IsTraversingOnBase ) {
		if(!db.IsThisScanned){
			CheckMap(db.map, db.marchStep, db.offsets, db.allBlock); 
			db.IsThisScanned = true; 
		}
	}
	else
	{ 
		CheckData(db.offsets, db.map, db.marchStep, db.value); 
	}

	while(db.distTraversed < maxDist && db.marchStep == 1){
		if(walkCover.x < walkCover.y && walkCover.x < walkCover.z){
			db.map.x += db.walkdir.x;
			db.distTraversed = walkCover.x;
			walkCover.x += db.unitStep.x;

			if(db.walkdir.x > 0) db.normal = left; else db.normal = right;
			
		}else if(walkCover.y < walkCover.x && walkCover.y < walkCover.z){
			db.map.y += db.walkdir.y;
			db.distTraversed = walkCover.y;
			walkCover.y += db.unitStep.y;
			
			if(db.walkdir.y > 0) db.normal = down; else db.normal = up;
			
		}else{
			db.map.z += db.walkdir.z;
			db.distTraversed = walkCover.z;
			walkCover.z += db.unitStep.z;
			
			if(db.walkdir.z > 0) db.normal = back; else db.normal = front;
		}
		if(!db.IsTraversingOnBase) 
		{ 
			CheckMap(db.map, db.marchStep, db.offsets, db.allBlock); 
		}
		else
		{
			CheckData(db.offsets, db.map, db.marchStep, db.value);
		}
		steps++;
	}
}

PayLoad TraverseRay(Ray ray, float maxDist) { 

	PayLoad hit;
	hit.d = maxDist;
	hit.collision = false;
	//if(debug == 5) return hit;
	
	//Truncate ray to worldspace
	float tmin = 0, tmax = 0;
	if(false){
		Volume worldBounds; worldBounds.minp = vec3(-0.01); worldBounds.maxp = worldSize+0.01;
		if( !IntersectRayVolume(ray, worldBounds, tmin, tmax)  || tmin > maxDist){ return hit; }//outside
		if(tmin < 0) { tmin = 0; }//inside box
		if(tmax > 0 && tmax < maxDist) maxDist = tmax;
		ray.pos += ray.dir*tmin; maxDist -= tmin;
	}
	
	//Truncate ray to brickmapspace
	ray.pos /= brickmapCapacity;
	ivec3 map = ivec3(floor(ray.pos));
	float marchStep = 1, totalMarchedDist = 0;

	//Prepairing DDA
	int offsets = 0;
	float thisDDADist = 0;
	bool thisIsThisScanned = false;
	vec3 unitStep; 
	ivec3 walkdir;
	{
		float yBx, zBx, xBy, zBy, xBz, yBz;
		yBx = ray.dir.y/ray.dir.x;
		zBx = ray.dir.z/ray.dir.x;
		xBy = ray.dir.x/ray.dir.y;
		zBy = ray.dir.z/ray.dir.y;
		xBz = ray.dir.x/ray.dir.z;
		yBz = ray.dir.y/ray.dir.z;
		
		unitStep = vec3( sqrt( 1 + yBx*yBx + zBx*zBx),
						 sqrt( 1 + xBy*xBy + zBy*zBy),
						 sqrt( 1 + xBz*xBz + yBz*yBz));
		
		if(ray.dir.x < 0) walkdir.x = -1; else walkdir.x = 1;
		if(ray.dir.y < 0) walkdir.y = -1; else walkdir.y = 1; 
		if(ray.dir.z < 0) walkdir.z = -1; else walkdir.z = 1;
	}		

	//Start RayTraverse
	while(maxDist > 0 && maxDist > 10){
		//Outer Branch of world
		//RayMarching
		if(marchStep > 1){
			marchStep--;
			ray.pos += ray.dir*(marchStep);
			maxDist -= marchStep*brickmapCapacity;
			totalMarchedDist += marchStep*brickmapCapacity;
			map = ivec3(floor(ray.pos)); 
			int temp;
			CheckMap(map, marchStep, offsets, temp);
		}
			
		//DDA
		if(marchStep == 1){
			DDABundle db;
			db.unitStep = unitStep; 
			db.walkdir = walkdir;
			db.map = map;
			db.offsets = 0;
			db.IsTraversingOnBase = false;
			db.IsThisScanned = thisIsThisScanned;
			DDARayTraverse(ray, maxDist/brickmapCapacity, db);
			hit.allBlock = db.allBlock;
			maxDist -= db.distTraversed*brickmapCapacity;
			totalMarchedDist += db.distTraversed*brickmapCapacity;
			thisDDADist = db.distTraversed;
			marchStep = db.marchStep;
			hit.normal = db.normal;
			map = db.map;
			offsets = db.offsets;
		}
		
		//Hit
		if(marchStep == 0){
			//Inner Branch of world
			if(hit.allBlock > 0 || debug == 3){
				hit.d = tmin + totalMarchedDist;
				hit.collision = true;
				hit.i = hit.allBlock;
				if(hit.allBlock == 0)
				hit.i = 1;
				return hit;
			}


			ray.pos += ray.dir * (thisDDADist + 0.02);
			Ray subRay = ray;
			subRay.pos *= brickmapCapacity;
			subRay.pos -= vec3(map*brickmapCapacity);
			ivec3 SubMap = ivec3(floor(subRay.pos));

			DDABundle db;
			db.unitStep = unitStep; 
			db.walkdir = walkdir;
			db.map = SubMap;
			db.offsets = offsets;
			db.IsTraversingOnBase = true;
			DDARayTraverse(subRay, maxDist, db);
			marchStep = db.marchStep;
			
			if(marchStep == -1)
			{
				marchStep = 1;
				thisIsThisScanned = true;
			}
			else if(marchStep == 0){
				hit.d = tmin + totalMarchedDist + db.distTraversed;
				if(db.normal != vec3(0))
				hit.normal = db.normal;
				hit.i = db.value;
				hit.collision = true;
				return hit;
			}
		}
	}

	//hit.collision = false;
	return hit;
}

#endif