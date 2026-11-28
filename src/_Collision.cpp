#include "_Collision.h"

_Collision::_Collision() {

}

_Collision::~_Collision() {

}

bool _Collision::isLinearCollision(vec2, vec2) {

    return false;
}

bool _Collision::isPlanarCollision(vec3, vec3) {

    return false;
}

bool _Collision::isRadialCollision(vec3 p1, vec3 p2, float r1, float r2, float thresh) {

    return (abs((r1 + r2) - (sqrt(pow(p1.x - p2.x, 2)) + sqrt(pow(p1.y - p2.y, 2)))) < thresh);

    return false;
}

bool _Collision::isCubicCollision(vec3, vec3) {

    return false;
}

bool _Collision::isSphereCollison(vec3 p1, vec3 p2, float r1, float r2, float thresh) {

    //overlap: distance between centers smaller than the two radii
    return (sqrt(pow(p1.x - p2.x, 2) + pow(p1.y - p2.y, 2) + pow(p1.z - p2.z, 2)) < (r1 + r2 + thresh));

    return false;
}
