#pragma once
#include "core.h"
#include "Particle.h"
#include "SpringDamper.h"
#include "Triangle.h"
#include <vector>

class Cloth{
public: 
    // Simulation components
    std::vector<Particle>     particles;
    std::vector<SpringDamper> springDampers;
    std::vector<Triangle>     triangles;

    // Grid dimensions
    int numRows;
    int numCols;

    // Simulation parameters
    glm::vec3 windVelocity;
    glm::vec3 gravity;
    float groundHeight;

    // For moving fixed particles via keyboard
    glm::vec3 fixedPointDelta;

    // Spring tuning
    float springConstant;
    float dampingConstant;

    Cloth();

    //different configurations
    void Init(int rows, int cols, float spacing);

    void Update(float deltaTime);
    void Draw(const glm::mat4& viewProjMtx, GLuint shader);
    void DrawImGui();

    void SimulateStep(float deltaTime);
    int  Index(int row, int col) const { return row * numCols + col; }

};