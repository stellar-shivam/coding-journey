#version 430

const float PI = 3.1415926535;
varying vec2 u_pos;
uniform float u_time;

float CircleShape(vec2 pos, float radius){
	return step(length(pos), radius);
}

float RectangleShape(vec2 pos, vec2 scale){
	pos += 0.5;
	scale = vec2(0.5) - scale * 0.5;
	vec2 shaper = vec2(step(scale.x, pos.x), step(scale.y, pos.y));
	shaper *= vec2(step(scale.x, 1.0 - pos.x), step(scale.y, 1.0 - pos.y));
	return shaper.x * shaper.y;
}

float PolygonShape(vec2 pos, float radius, float sides){
	pos *= 2.0;
	float angle = atan(pos.x, pos.y);
	float slice = PI * 2.0 / sides;

	return step(cos(floor(0.5 + angle / slice) * slice - angle) * length(pos), radius);
}

mat2 Scale(vec2 scale){
	return mat2(scale.x, 0.0, 0.0, scale.y);
}

mat2 Rotate(float angle){
	return mat2(cos(angle), -sin(angle), sin(angle), cos(angle));
}

vec3 WaterCol1(vec2 coord){
	coord *= 6.0;

	for(int n = 1; n < 8; ++ n){
		float i = float(n);
		coord += vec2(0.7 / i * sin(i * coord.y + u_time + 0.3 * i) + 0.8, 0.4 / i * sin(coord.x + u_time + 0.3 * i) + 1.6);
	}
	return vec3(0.5 * sin(coord.x) + 0.5, 0.5 * sin(coord.y) + 0.5, sin(coord.x + coord.y));
}

void main(){
	vec3 col = vec3(0.0);
	vec2 coord = u_pos;

	vec3 backCol = WaterCol1(coord);

	//Shapes
	vec2 translate = vec2(0, 0.5 * sin(u_time) - 0.5);
	coord += translate * 0.5;
	coord = Scale(vec2(1.8)) * coord;
	coord = Rotate(u_time*4.0) * coord;

	float circle = CircleShape(coord, 0.3);
	float rectangle = RectangleShape(coord, vec2(0.5, 0.5));
	float polygon = PolygonShape(coord, 0.5, 9.0);

	float shapes =  clamp((circle + rectangle - 2 * polygon), 0.0, 1.0);
	vec3 shapeCol = vec3(sin(u_time), cos(u_time), 1.0);
	//~Shapes
	
	col = shapeCol * shapes + backCol * (1.0 - shapes);

	gl_FragColor = vec4(col, 1.0);
}