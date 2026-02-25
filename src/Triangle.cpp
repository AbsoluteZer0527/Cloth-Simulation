#include "Triangle.h"

Triangle::Triangle() {
    P1 = P2 = P3 = nullptr;
    rho = 1.225f;   // air density kg/m^3
    cd  = 1.28f;    // flat plate drag coefficient
}

Triangle::Triangle(Particle* p1, Particle* p2, Particle* p3) {
    P1 = p1;
    P2 = p2;
    P3 = p3;
    rho = 1.225f;
    cd  = 1.28f;
}

void Triangle::ComputeForce(const glm::vec3& windVelocity) {
    glm::vec3 vSurface = (P1->velocity + P2->velocity + P3->velocity) / 3.0f;
    glm::vec3 v = vSurface - windVelocity;

    float vLen = glm::length(v);
    if (vLen < 0.0001f) return; //no wind

    //compute normal
    glm::vec3 crossVec = glm::cross(P2->position - P1->position, P3->position - P1->position);
    float crossLen = glm::length(crossVec);
    if(crossLen < 0.0001f) return; // degenerate triangle

    glm::vec3 n = crossVec / crossLen;

    //areas
    float a0 = 0.5f * crossLen; // actual triangle area
    float a  = a0 * glm::dot(v / vLen, n); // cross-sectional area

    //aerodynamic force
    glm::vec3 fAero = -0.5f * rho * vLen * vLen * cd * a * n;
    glm::vec3 fEach = fAero / 3.0f; //splited across 3

    P1->ApplyForce(fEach);
    P2->ApplyForce(fEach);
    P3->ApplyForce(fEach);

    //smooth shading.
    P1->normal += n;
    P2->normal += n;
    P3->normal += n;
}