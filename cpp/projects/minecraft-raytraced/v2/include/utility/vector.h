#pragma once
#include <cmath>
#include <iostream>
using namespace std;

struct vec2f{
	float x, y;
};
struct vec3f{
	float x, y, z;

	//Addition
	vec3f operator+(vec3f other){
		return vec3f {x+other.x, y+other.y, z+other.z};
	}
	vec3f operator+(float other){
		return vec3f {x+other, y+other, z+other};
	}
	void operator+=(vec3f other){
		this->x +=other.x;
		this->y +=other.y;
		this->z +=other.z;
	}
	void operator+=(float other){
		this->x +=other;
		this->y +=other;
		this->z +=other;
	}

	//Subtraction
	vec3f operator-(vec3f other){
		return vec3f {x-other.x, y-other.y, z-other.z};
	}
	vec3f operator-(float other){
		return vec3f {x-other, y-other, z-other};
	}
	void operator-=(vec3f other){
		this->x -=other.x;
		this->y -=other.y;
		this->z -=other.z;
	}
	void operator-=(float other){
		this->x -=other;
		this->y -=other;
		this->z -=other;
	}

	//Multiplication
	vec3f operator*(vec3f other){
		return vec3f {x*other.x, y*other.y, z*other.z};
	}
	vec3f operator*(float other){
		return vec3f {x*other, y*other, z*other};
	}
	void operator*=(vec3f other){
		this->x *=other.x;
		this->y *=other.y;
		this->z *=other.z;
	}
	void operator*=(float other){
		this->x *=other;
		this->y *=other;
		this->z *=other;
	}

	//Division
	vec3f operator/(vec3f other){
		return vec3f {x/other.x, y/other.y, z/other.z};
	}
	vec3f operator/(float other){
		return vec3f {x/other, y/other, z/other};
	}
	void operator/=(vec3f other){
		this->x /=other.x;
		this->y /=other.y;
		this->z /=other.z;
	}
	void operator/=(float other){
		this->x /=other;
		this->y /=other;
		this->z /=other;
	}

	//Equals
	void operator=(float other){
		this->x = other,this->y = other, this->z = other;
	}
	bool operator==(vec3f other){
		return x==other.x && y==other.y && z==other.z;
	}
	bool operator==(float other){
		return x==other && y==other && z==other;
	}

	//Not Equals
	bool operator!=(vec3f other){
		return x!=other.x || y!=other.y || z!=other.z;
	}
	bool operator!=(float other){
		return x!=other || y!=other || z!=other;
	}

	//Greater Than
	bool operator>(float other){
		return x>other || y>other || z>other;
	}

	//Miscellanious
	void normalize() {
		float magnitude = std::sqrt(x * x + y * y + z * z);
        if (magnitude > 0.0f){
            x /= magnitude;
            y /= magnitude;
            z /= magnitude;
		}
    }
};

struct vec3i{
	int x, y, z;
	
	//Addition
	vec3i operator+(vec3i other){
		return vec3i {x+other.x, y+other.y, z+other.z};
	}
	vec3i operator+(int other){
		return vec3i {x+other, y+other, z+other};
	}
	void operator+=(vec3i other){
		this->x +other.x;
		this->y +other.y;
		this->z +other.z;
	}
	void operator+=(int other){
		this->x +other;
		this->y +other;
		this->z +other;
	}
	
	//Subtraction
	vec3i operator-(vec3i other){
		return vec3i {x-other.x, y-other.y, z-other.z};
	}
	vec3i operator-(int other){
		return vec3i {x-other, y-other, z-other};
	}
	void operator-=(vec3i other){
		this->x -other.x;
		this->y -other.y;
		this->z -other.z;
	}
	void operator-=(int other){
		this->x -other;
		this->y -other;
		this->z -other;
	}
	
	//Multiplication
	vec3i operator*(vec3i other){
		return vec3i {x*other.x, y*other.y, z*other.z};
	}
	vec3i operator*(int other){
		return vec3i {x*other, y*other, z*other};
	}
	void operator*=(vec3i other){
		this->x *other.x;
		this->y *other.y;
		this->z *other.z;
	}
	void operator*=(int other){
		this->x *other;
		this->y *other;
		this->z *other;
	}
	
	//Division
	vec3i operator/(vec3i other){
		return vec3i {x/other.x, y/other.y, z/other.z};
	}
	vec3i operator/(int other){
		return vec3i {x/other, y/other, z/other};
	}
	void operator/=(vec3i other){
		this->x /other.x;
		this->y /other.y;
		this->z /other.z;
	}
	void operator/=(int other){
		this->x /other;
		this->y /other;
		this->z /other;
	}
	
	//Equals
	void operator=(int other){
		this->x = other, this->y = other, this->z = other;
	}
	bool operator==(vec3i other){
		return x==other.x && y==other.y && z==other.z;
	}
	bool operator==(int other){
		return x==other && y==other && z==other;
	}
	
	//Not Equals
	bool operator!=(vec3i other){
		return x!=other.x || y!=other.y || z!=other.z;
	}
	bool operator!=(int other){
		return x!=other || y!=other || z!=other;
	}
};

float DotProduct(vec3f a, vec3f b){
	return a.x * b.x + a.y * b.y + a.z * b.z;
}
float Distance(vec3f a, vec3f b){
	return sqrt((b.x - a.x)*(b.x - a.x) + (b.y - a.y)*(b.y - a.y) + (b.z - a.z)*(b.z - a.z));
}
void Log(vec3f a){
	std::cout << a.x <<"," << a.y <<","<< a.z << std::endl;
}
vec3f Lerp(vec3f a, vec3f b, float value){
	vec3f delta;
	delta = b - a;
	return a + delta*value;
}

void Lerp2(vec3f &a, vec3f b, float &value){
	b -= a;
	b*= value;
	a += b;
}


