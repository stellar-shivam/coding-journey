#ifndef RAY_GLSL
#define RAY_GLSL

struct Ray{
	vec3 pos;
	vec3 dir;
};

#endif



#ifndef VOLUME_GLSL
#define VOLUME_GLSL

struct Volume{
	vec3 minp;
	vec3 maxp;
};


bool IntersectPointVolume(vec3 p, Volume b){
	if(p.x < b.minp.x || p.x > b.maxp.x) return false;
	if(p.y < b.minp.y || p.y > b.maxp.y) return false;
	if(p.z < b.minp.z || p.z > b.maxp.z) return false;
	return true;
}

bool IntersectRayVolume( Ray r, Volume b, out float tmin, out float tmax) {
    vec3 invDir = 1.0 / r.dir;
    vec3 t0s = (b.minp - r.pos) * invDir;
    vec3 t1s = (b.maxp - r.pos) * invDir;
    vec3 tsmaller = min(t0s, t1s);
    vec3 tbigger = max(t0s, t1s);
    tmin = max(max(tsmaller.x, tsmaller.y), tsmaller.z);
    tmax = min(min(tbigger.x, tbigger.y), tbigger.z);
    return tmax >= max(tmin, 0.0);
}

#endif