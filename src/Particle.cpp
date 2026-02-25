#include "Particle.h"

Particle::Particle(){
    position = glm::vec3(0.0f);
    velocity = glm::vec3(0.0f);
    force = glm::vec3(0.0f);
    normal = glm::vec3(0.0f);
    mass = 1.0f;
    fixed = false;
}

//add all the forces, called by other classes
void Particle::ApplyForce(const glm::vec3& f){
    force += f;
}

//Core physics
void Particle::Integrate(float deltaTime){
    if(fixed) return;

    //Newton 2nd law
    glm::vec3 acceleration = force / mass;

    //Euler
    velocity += acceleration * deltaTime;
    position += velocity * deltaTime;

    force = glm::vec3(0.0f);
}