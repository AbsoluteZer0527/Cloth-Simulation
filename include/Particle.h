#pragma once
#include "core.h"

class Particle {
public:
    glm::vec3 position;
    glm::vec3 velocity;
    glm::vec3 force;
    glm::vec3 normal;
    float mass;
    //pin the cloth up
    bool fixed;

    Particle();

    void ApplyForce(const glm::vec3& f);
    void Integrate(float deltaTime);
};