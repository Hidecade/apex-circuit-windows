#pragma once
#include "CarMesh.h"
namespace apex {
// Tiny faces (primarily lettering, wheel markings and seams) are subpixel
// beyond 180m. Major body/wing/tread facets retain the authored silhouette.
inline bool farCarTriangle(const MeshTriangle&t){
 if(t.tint>=2&&t.tint<=17)return false;
 double ax=t.vertices[3]-t.vertices[0],ay=t.vertices[4]-t.vertices[1],az=t.vertices[5]-t.vertices[2];
 double bx=t.vertices[6]-t.vertices[0],by=t.vertices[7]-t.vertices[1],bz=t.vertices[8]-t.vertices[2];
 double x=ay*bz-az*by,y=az*bx-ax*bz,z=ax*by-ay*bx;
 return x*x+y*y+z*z>=.005*.005;
}
}
