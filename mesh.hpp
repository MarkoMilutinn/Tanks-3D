// mesh.hpp - jedan deo modela: svoj VAO/VBO/EBO, ime, materijal (boja) i opcione teksture.
// Izmene u odnosu na vezbe: dodato ime, materijal (kD, kS, shine) i uUseTex.
#ifndef MESH_H
#define MESH_H

#include <GL/glew.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include "shader.hpp"

#include <cstddef>
#include <string>
#include <vector>
using namespace std;

struct Vertex {
    glm::vec3 Position;
    glm::vec3 Normal;
    glm::vec2 TexCoords;
};

struct Texture {
    unsigned int id;
    string type;
    string path;
};

// Materijal ucitan iz MTL fajla (Kd, Ks, Ns).
struct Material {
    glm::vec3 kD = glm::vec3(0.8f);
    glm::vec3 kS = glm::vec3(0.2f);
    float shine = 32.0f;
};

class Mesh {
public:
    vector<Vertex>       vertices;
    vector<unsigned int> indices;
    vector<Texture>      textures;
    Material             material;
    string               name;     // npr. "turret_Cylinder.012" - po njemu biramo deo za crtanje
    unsigned int VAO = 0;

    Mesh(vector<Vertex> vertices, vector<unsigned int> indices, vector<Texture> textures,
        Material material, string name)
    {
        this->vertices = vertices;
        this->indices = indices;
        this->textures = textures;
        this->material = material;
        this->name = name;
        setupMesh();
    }

    // Crta mesh: salje materijal u shader, veze teksture (ako ih ima) i crta trouglove.
    // Poziva se iz Model::Draw / Model::DrawPart, posle sto je model matrica vec poslata.
    void Draw(Shader& shader)
    {
        shader.setVec3("uMaterial.kD", material.kD);
        shader.setVec3("uMaterial.kS", material.kS);
        shader.setFloat("uMaterial.shine", material.shine);

        unsigned int diffuseNr = 1;
        unsigned int specularNr = 1;
        bool hasDiffuse = false;
        for (unsigned int i = 0; i < textures.size(); i++)
        {
            glActiveTexture(GL_TEXTURE0 + i);
            string number;
            string tname = textures[i].type;
            if (tname == "uDiffMap") { number = std::to_string(diffuseNr++); hasDiffuse = true; }
            else number = std::to_string(specularNr++);
            glUniform1i(glGetUniformLocation(shader.ID, (tname + number).c_str()), i);
            glBindTexture(GL_TEXTURE_2D, textures[i].id);
        }
        shader.setInt("uUseTex", hasDiffuse ? 1 : 0);

        glBindVertexArray(VAO);
        glDrawElements(GL_TRIANGLES, static_cast<unsigned int>(indices.size()), GL_UNSIGNED_INT, 0);
        glBindVertexArray(0);

        glActiveTexture(GL_TEXTURE0);
    }

    // Oslobadja GPU memoriju (poziva se pri zatvaranju programa).
    void Destroy()
    {
        glDeleteBuffers(1, &VBO);
        glDeleteBuffers(1, &EBO);
        glDeleteVertexArrays(1, &VAO);
    }

private:
    unsigned int VBO = 0, EBO = 0;

    // Pravi bafere i salje podatke na GPU JEDNOM (GL_STATIC_DRAW), u petlji se samo crta.
    void setupMesh()
    {
        glGenVertexArrays(1, &VAO);
        glGenBuffers(1, &VBO);
        glGenBuffers(1, &EBO);

        glBindVertexArray(VAO);
        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), &vertices[0], GL_STATIC_DRAW);

        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), &indices[0], GL_STATIC_DRAW);

        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)0);
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, Normal));
        glEnableVertexAttribArray(2);
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, TexCoords));

        glBindVertexArray(0);
    }
};
#endif