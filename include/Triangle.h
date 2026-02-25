#pragma once
#include "core.h"
#include "Particle.h"

class Triangle {
public: 
    Particle* P1;
    Particle* P2;
    Particle* P3;

    float rho;   // air density
    float cd;    // drag coefficient

    Triangle();
    Triangle(Particle* p1, Particle* p2, Particle* p3);

    void ComputeForce(const glm::vec3& windVelocity);
};