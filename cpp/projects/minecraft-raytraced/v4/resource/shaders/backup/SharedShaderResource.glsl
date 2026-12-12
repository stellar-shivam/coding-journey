#ifndef SHARED_SHADER_RESOURCE_GLSL
#define SHARED_SHADER_RESOURCE_GLSL

//STRUCTS
struct Ray{
	vec3 pos;
	vec3 dir;
};

struct Brick {
	int fill;
	int locationIndex;
	int allBlock;
};

struct Box{
	vec3 minp;
	vec3 maxp;
};

struct Rect{
	vec2 pos;
	vec2 dim;
};

struct PayLoad{
	float d;
	bool collision;
	int i;
	vec3 normal;
	vec3 col;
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

struct Light {
    vec3 position;
    vec3 color;
    float intensity;
};

//BUFFERS
layout(std430, binding = 0) buffer SSBO0 {
    Brick bricks[];
};

layout(std430, binding = 1) buffer SSBO1 {
    int data[];
};

//UNIFORMS
uniform int brickmapBlockPerBrick, debug;
uniform float view = 50, aspectRatio = 1, fov = 1.5;
uniform vec2 offsetWorld;
uniform vec3 cam, camrot, worldSize, brickmapSize;
const vec3 right = vec3(1, 0, 0), left = vec3(-1, 0, 0);
const vec3 up = vec3(0, 1, 0), down = vec3(0, -1, 0);
const vec3 front = vec3(0, 0, 1), back = vec3(0, 0, -1);
float steps = 0;

//FUNCTIONS

bool IntersectPointBox(vec3 p, Box b){
	if(p.x < b.minp.x || p.x > b.maxp.x) return false;
	if(p.y < b.minp.y || p.y > b.maxp.y) return false;
	if(p.z < b.minp.z || p.z > b.maxp.z) return false;
	return true;
}

bool IntersectRayBox( Ray r, Box b, out float tmin, out float tmax) {
    vec3 invDir = 1.0 / r.dir;
    vec3 t0s = (b.minp - r.pos) * invDir;
    vec3 t1s = (b.maxp - r.pos) * invDir;
    vec3 tsmaller = min(t0s, t1s);
    vec3 tbigger = max(t0s, t1s);
    tmin = max(max(tsmaller.x, tsmaller.y), tsmaller.z);
    tmax = min(min(tbigger.x, tbigger.y), tbigger.z);
    return tmax >= max(tmin, 0.0);
}

void InitializeRay(out Ray ray, vec2 coord){
		float degreeToRadian  = 1.0/57.2957795;
		float sinrotH   = sin(camrot.x* degreeToRadian );
		float cosrotH   = cos(camrot.x* degreeToRadian );
		float sinrotV   = sin(camrot.y* degreeToRadian );
		float cosrotV   = cos(camrot.y* degreeToRadian );
		float sinrotH90 = sin((camrot.x+90.0)* degreeToRadian );
		float cosrotH90 = cos((camrot.x+90.0)* degreeToRadian );
		float sinrotV90 = sin((camrot.y+90.0)* degreeToRadian );
		float cosrotV90 = cos((camrot.y+90.0)* degreeToRadian );
		float srhMcrv   = sinrotH * cosrotV;
		float crv90Msrh = cosrotV90 * sinrotH;
		float crhMcrv   = cosrotH * cosrotV;
		float crv90Mcrh = cosrotV90 * cosrotH;
		float u   		= coord.x*fov;
		float v   		= coord.y*aspectRatio*fov;
		
		ray.pos   = cam;
		ray.dir = vec3( srhMcrv + sinrotH90 * u + crv90Msrh * v,
					 sinrotV + sinrotV90 * v,
					 crhMcrv + cosrotH90 * u + crv90Mcrh * v);
		ray.dir /= fov;
		ray.dir = normalize(ray.dir);
}


void CheckMap(ivec3 map, out float march, out int offsets, out int allBlock){
	//Loop map
	if(true){
		if(map.x > 0) map.x %= int(brickmapSize.x);
		else map.x = (int(brickmapSize.x) - (abs(map.x) % int(brickmapSize.x)))-1;
		if(map.z > 0) map.z %= int(brickmapSize.z);
		else map.z = (int(brickmapSize.z) - (abs(map.z) % int(brickmapSize.z)))-1;
	}
	vec3 transoffset = vec3(offsetWorld.x, 0, offsetWorld.y);
	Box brickmapBounds;
	brickmapBounds.minp = transoffset;
	brickmapBounds.maxp = brickmapSize -1 + transoffset;
	if(IntersectPointBox(vec3(map), brickmapBounds)){
		
		int i =  int(map.z*brickmapSize.y*brickmapSize.x + map.y * brickmapSize.x + map.x);
		march = float(bricks[i].fill);
		offsets = bricks[i].locationIndex;
		allBlock = bricks[i].allBlock;
	}
	else{
		march = 1;
	}
	//if(allBlock == 2 && debug == 1) march = 1;
}

 void CheckData(int offsets, ivec3 loc, out float march, out int value){
	 Box brickBounds;
	 brickBounds.minp = vec3(0);
	 brickBounds.maxp = vec3(brickmapBlockPerBrick - 1);
	 if(IntersectPointBox(vec3(loc), brickBounds)){
		 int i = int(offsets + loc.z * brickmapBlockPerBrick * brickmapBlockPerBrick + loc.y * brickmapBlockPerBrick + loc.x);
		 value = data[i];
		 if(value == 0){
			 march = 1;
		 }
		 else{
			 march = 0;
		 }
	 }
	 else{
		 march = -1;
	 }
	 if(value == 2 && debug == 1) march = 1;
 }

void DDARayTraverse(Ray ray, float maxDist, out DDABundle db){
	db.marchStep = 1;
	db.distTraversed = 0;
	vec3 walkCover;

	if(ray.dir.x < 0) walkCover.x = (ray.pos.x - db.map.x) * db.unitStep.x; else walkCover.x = (db.map.x + 1 - ray.pos.x) * db.unitStep.x;			
	if(ray.dir.y < 0) walkCover.y = (ray.pos.y - db.map.y) * db.unitStep.y; else walkCover.y = (db.map.y + 1 - ray.pos.y) * db.unitStep.y;
	if(ray.dir.z < 0) walkCover.z = (ray.pos.z - db.map.z) * db.unitStep.z; else walkCover.z = (db.map.z + 1 - ray.pos.z) * db.unitStep.z;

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

	/*if(db.marchStep != 1){
		return;
	}*/

	while(db.distTraversed < maxDist && db.marchStep == 1){
		if(walkCover.x < walkCover.y && walkCover.x < walkCover.z){
			db.map.x += db.walkdir.x;
			db.distTraversed = walkCover.x;
			walkCover.x += db.unitStep.x;
			
			//db.normal = vec3(sign(db.walkdir.x), 0, 0);
			if(db.walkdir.x > 0) db.normal = left; else db.normal = right;
			
		}else if(walkCover.y < walkCover.x && walkCover.y < walkCover.z){
			db.map.y += db.walkdir.y;
			db.distTraversed = walkCover.y;
			walkCover.y += db.unitStep.y;
			
			//db.normal = vec3(0 ,sign(db.walkdir.y), 0);
			if(db.walkdir.y > 0) db.normal = down; else db.normal = up;
			
		}else{
			db.map.z += db.walkdir.z;
			db.distTraversed = walkCover.z;
			walkCover.z += db.unitStep.z;
			
			//db.normal = vec3(0, 0, sign(db.walkdir.z));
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

	//db.normal *= -1;

	/*if(db.marchStep == 0)
	{
		if(db.distTraversed == walkCover.x + db.unitStep.x){
			if(db.walkdir.x > 0) db.normal = left;
			else db.normal = right;
		}
		else if(db.distTraversed == walkCover.y + db.unitStep.y){
			if(db.walkdir.y > 0) db.normal = down;
			else db.normal = up;
		}
		else if(db.distTraversed == walkCover.z + db.unitStep.z){
			if(db.walkdir.z > 0) db.normal = back;
			else db.normal = front;
		}		
	}*/
	

	/*if(db.marchStep == 0){
		if(walkCover.x > walkCover.y && walkCover.x > walkCover.z){
			//db.normal = vec3(0 - sign(db.walkdir.x), 0, 0);
			if(db.walkdir.x > 0) db.normal = left;
			else db.normal = right;
			
		}else if(walkCover.y > walkCover.x && walkCover.y > walkCover.z){
			//db.normal = vec3(0 ,0 - sign(db.walkdir.y), 0);
			if(db.walkdir.y > 0) db.normal = down;
			else db.normal = up;
			
		}else{
			//db.normal = vec3(0, 0, 0 - sign(db.walkdir.z));
			if(db.walkdir.z > 0) db.normal = back;
			else db.normal = front;
		}
	}*/
}

PayLoad TraverseRay(Ray ray, float maxDist) { 
	PayLoad hit;
	hit.collision = false;
	
	//Truncate ray to worldspace
	float tmin = 0, tmax = 0;
	if(false){
		Box worldBounds; worldBounds.minp = vec3(-0.01); worldBounds.maxp = worldSize+0.01;
		if( !IntersectRayBox(ray, worldBounds, tmin, tmax)  || tmin > maxDist){ return hit; }//outside
		if(tmin < 0) { tmin = 0; }//inside box
		if(tmax > 0 && tmax < maxDist) maxDist = tmax;
		ray.pos += ray.dir*tmin; maxDist -= tmin;
	}
	
	//Truncate ray to brickmapspace
	ray.pos /= brickmapBlockPerBrick;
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
			maxDist -= marchStep*brickmapBlockPerBrick;
			totalMarchedDist += marchStep*brickmapBlockPerBrick;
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
			DDARayTraverse(ray, maxDist/brickmapBlockPerBrick, db);
			hit.allBlock = db.allBlock;
			maxDist -= db.distTraversed*brickmapBlockPerBrick;
			totalMarchedDist += db.distTraversed*brickmapBlockPerBrick;
			thisDDADist = db.distTraversed;
			marchStep = db.marchStep;
			hit.normal = db.normal;
			map = db.map;
			offsets = db.offsets;
		}
		
		//Hit
		if(marchStep == 0){
			//Inner Branch of world
			if(hit.allBlock > 0 || debug == 3 || debug == 4){
				hit.d = tmin + totalMarchedDist;
				hit.collision = true;
				hit.i = hit.allBlock;
				return hit;
			}


			ray.pos += ray.dir * (thisDDADist + 0.01);
			Ray subRay = ray; 
			subRay.pos *= brickmapBlockPerBrick;
			subRay.pos -= vec3(map*brickmapBlockPerBrick);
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
	
	hit.collision = false;
	return hit;
}
#endif