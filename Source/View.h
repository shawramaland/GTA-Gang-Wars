#pragma once
#include "Encounter.h"

namespace wz {
// Native projection is in pixel units. Allow space for the full silhouette
// and some camera motion. Do not assume the camera faces where the ped looks.
inline bool outsideFrame(Vec screen,int width,int height,float radius) {
    if(width<200 || height<100 || width>32768 || height>32768 ||
       !std::isfinite(screen.x) || !std::isfinite(screen.y) || !(screen.z>1.f)) return false;
    float border=width*(.055f+1.3f*radius/screen.z);
    return screen.x < -border || screen.x>width+border || screen.y < -border || screen.y>height+border;
}
template<class Visible>
bool blockedView(Vec eye, Vec p, float radius, Visible line) {
    if(!valid(eye) || !valid(p) || square(eye-p)<8.f*8.f || square(eye-p)>100.f*100.f) return false;
    // A single pole across a ped's center must not count as full concealment.
    Vec edge=across(unit(p-eye))*(radius>2.f ? 2.45f : .48f);
    Vec top=p+Vec{0,0,1.f}, bottom=p-Vec{0,0,.72f};
    return !line(eye,p) && !line(eye,top) && !line(eye,bottom) && !line(eye,top+edge)
        && !line(eye,top-edge) && !line(eye,bottom+edge) && !line(eye,bottom-edge);
}
}
