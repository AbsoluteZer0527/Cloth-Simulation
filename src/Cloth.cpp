#include "Cloth.h"
#include <imgui.h>

Cloth::Cloth() {
    numRows = 0;
    numCols = 0;
    gravity = glm::vec3(0.0f, -9.8f, 0.0f);
    windVelocity = glm::vec3(0.0f);
    groundHeight = -2.0f;
    fixedPointDelta = glm::vec3(0.0f);
    springConstant = 100.0f;
    dampingConstant = 1.0f;
}

void Cloth::Init(int rows, int cols, float spacing){
    numRows = rows;
    numCols = cols;

    //particles
    particles.resize(rows * cols);
    for(int r = 0; r < rows; r++){
        for(int c = 0; c < cols; c++){
            Particle& p = particles[Index(r, c)];
            // lay cloth flat in XZ plane, hanging down from top row
            p.position = glm::vec3(c * spacing, -(r * spacing), 0.0f);
            p.velocity = glm::vec3(0.0f);
            p.mass = 0.1f;
            p.fixed = (r == 0);   // fix entire top row
        }
    }

    //Spring Dampers
    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            // Horizontal — connect (r,c) to (r, c+1)
            if (c < cols - 1) {
                springDampers.emplace_back(
                    &particles[Index(r, c)],
                    &particles[Index(r, c + 1)],
                    springConstant, dampingConstant
                );
            }
            // Vertical — connect (r,c) to (r+1, c)
            if (r < rows - 1) {
                springDampers.emplace_back(
                    &particles[Index(r, c)],
                    &particles[Index(r + 1, c)],
                    springConstant, dampingConstant
                );
            }
            // Diagonal — connect (r,c) to (r+1, c+1)
            if (r < rows - 1 && c < cols - 1) {
                springDampers.emplace_back(
                    &particles[Index(r, c)],
                    &particles[Index(r + 1, c + 1)],
                    springConstant, dampingConstant
                );
                // Cross diagonal — (r+1,c) to (r, c+1)
                springDampers.emplace_back(
                    &particles[Index(r + 1, c)],
                    &particles[Index(r, c + 1)],
                    springConstant, dampingConstant
                );
            }
        }
    }
    //Triangles
    // Each quad cell (r,c) → (r,c+1) → (r+1,c) → (r+1,c+1)
    // Split into 2 triangles
    for (int r = 0; r < rows - 1; r++) {
        for (int c = 0; c < cols - 1; c++) {
            Particle* A = &particles[Index(r,     c    )];
            Particle* B = &particles[Index(r,     c + 1)];
            Particle* C = &particles[Index(r + 1, c    )];
            Particle* D = &particles[Index(r + 1, c + 1)];

            triangles.emplace_back(A, C, B);   // lower-left triangle
            triangles.emplace_back(B, C, D);   // upper-right triangle
        }
    }
}

void Cloth::SimulateStep(float deltaTime) {
    //Zero all particle normals
    for (Particle& p : particles)
        p.normal = glm::vec3(0.0f);

    //Apply gravity
    for (Particle& p : particles)
        p.ApplyForce(gravity * p.mass);

    //Spring-damper forces
    for (SpringDamper& sd : springDampers)
        sd.ComputeForce();

    //Aerodynamic forces + normal accumulation
    for (Triangle& t : triangles)
        t.ComputeForce(windVelocity);

    //Normalize particle normals
    for (Particle& p : particles) {
        float len = glm::length(p.normal);
        if (len > 0.0001f)
            p.normal /= len;
    }

    //Integrate
    for (Particle& p : particles)
        p.Integrate(deltaTime);

    //Ground collision
    for (Particle& p : particles) {
        if (p.position.y < groundHeight) {
            p.position.y = groundHeight;
            if (p.velocity.y < 0.0f)
                p.velocity.y = 0.0f;
        }
    }
}

void Cloth::Update(float deltaTime) {
    // Move fixed particles based on user input
    for (Particle& p : particles) {
        if (p.fixed)
            p.position += fixedPointDelta;
    }
    fixedPointDelta = glm::vec3(0.0f);  // consume delta

    // Oversample for stability
    int subSteps = 10;
    float dt = deltaTime / subSteps;
    for (int i = 0; i < subSteps; i++)
        SimulateStep(dt);
}

void Cloth::Draw(const glm::mat4& viewProjMtx, GLuint shader) {
    glUseProgram(shader);

    // viewProj — already have this
    glUniformMatrix4fv(glGetUniformLocation(shader, "viewProj"),
                       1, GL_FALSE, &viewProjMtx[0][0]);

    // model — cloth lives in world space already, so identity is fine
    glm::mat4 model = glm::mat4(1.0f);
    glUniformMatrix4fv(glGetUniformLocation(shader, "model"),
                       1, GL_FALSE, &model[0][0]);

    // DiffuseColor — cloth color
    glUniform3f(glGetUniformLocation(shader, "DiffuseColor"), 0.8f, 0.7f, 0.6f);

    // Draw triangles
    glBegin(GL_TRIANGLES);
    for (Triangle& t : triangles) {
        glNormal3fv(&t.P1->normal[0]);
        glVertex3fv(&t.P1->position[0]);

        glNormal3fv(&t.P2->normal[0]);
        glVertex3fv(&t.P2->position[0]);

        glNormal3fv(&t.P3->normal[0]);
        glVertex3fv(&t.P3->position[0]);
    }
    glEnd();

    // Wireframe
    glUniform3f(glGetUniformLocation(shader, "DiffuseColor"), 0.0f, 1.0f, 0.8f);
    glBegin(GL_LINES);
    for (SpringDamper& sd : springDampers) {
        glVertex3fv(&sd.P1->position[0]);
        glVertex3fv(&sd.P2->position[0]);
    }
    glEnd();
}

void Cloth::DrawImGui() {
    ImGui::Text("Cloth Controls");
    ImGui::Separator();

    ImGui::SliderFloat3("Wind Velocity", &windVelocity[0], -20.0f, 20.0f);
    ImGui::SliderFloat("Spring Constant", &springConstant, 1.0f, 500.0f);
    ImGui::SliderFloat("Damping Constant", &dampingConstant, 0.0f, 10.0f);
    ImGui::SliderFloat("Ground Height", &groundHeight, -5.0f, 0.0f);

    ImGui::Separator();
    ImGui::Text("Move Fixed Particles: WASD + QE");
    ImGui::Text("Particles: %d | Springs: %d | Triangles: %d",
        (int)particles.size(),
        (int)springDampers.size(),
        (int)triangles.size());

    if (ImGui::Button("Reset Cloth")) {
    particles.clear();
    springDampers.clear();
    triangles.clear();
    Init(numRows, numCols, 0.3f);
}
}