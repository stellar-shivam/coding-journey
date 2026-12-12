#ifndef RECT_GLSL
#define RECT_GLSL

struct Rect{
	vec2 pos;
	vec2 dim;
};

bool IntersectPointRect(vec2 pos, Rect r){
	if(pos.x < r.pos.x || pos.x > r.pos.x + r.dim.x) return false;
	if(pos.y < r.pos.y || pos.y > r.pos.y + r.dim.y) return false;
	return true;
}

void DrawRect(Rect r, vec3 col){
	if(IntersectPointRect((pos+1)/2, r))
	{	
		gl_FragColor = vec4(col,1); return;
	}
}

#endif