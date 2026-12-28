// model.hpp - ucitava 3D model preko Assimp-a i pravi po jedan Mesh za svaki deo.
// Izmene u odnosu na vezbe: ime dela (iz cvora), materijal iz MTL-a (Kd, Ks, Ns),
// DrawPart (crta samo delove ciji naziv pocinje zadatim prefiksom), Destroy.
#ifndef MODEL_H
#define MODEL_H
#define STB_IMAGE_IMPLEMENTATION   // kad dodamo Util.cpp, ovu liniju izbrisati iz jednog od dva fajla
#include "stb_image.h"

#include <GL/glew.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>

#include "mesh.hpp"
#include "shader.hpp"

#include <string>
#include <cstring>
#include <fstream>
#include <sstream>
#include <iostream>
#include <map>
#include <vector>

using namespace std;

unsigned int TextureFromFile(const char* path, const string& directory, bool gamma = false);

class Model
{
public:
    vector<Texture> textures_loaded;
    vector<Mesh>    meshes;
    string directory;
    bool gammaCorrection;
    bool loaded = false;

    Model(string const& path, bool gamma = false) : gammaCorrection(gamma)
    {
        loadModel(path);
    }

    // Crta ceo model (svi meshevi).
    void Draw(Shader& shader)
    {
        for (unsigned int i = 0; i < meshes.size(); i++)
            meshes[i].Draw(shader);
    }

    // Crta samo meshove ciji naziv pocinje sa prefix (npr. "turret", "maingun").
    // Model matrica (uM) mora biti poslata PRE poziva.
    void DrawPart(Shader& shader, const string& prefix)
    {
        for (unsigned int i = 0; i < meshes.size(); i++)
            if (meshes[i].name.compare(0, prefix.size(), prefix) == 0)
                meshes[i].Draw(shader);
    }

    // Ispisuje imena i velicine meshova (za proveru da je ucitavanje dobro).
    void PrintParts() const
    {
        for (const auto& m : meshes)
            cout << "  mesh \"" << m.name << "\"  temena: " << m.vertices.size()
            << "  trouglova: " << m.indices.size() / 3
            << "  kD=(" << m.material.kD.r << "," << m.material.kD.g << "," << m.material.kD.b << ")" << endl;
    }

    void Destroy()
    {
        for (auto& m : meshes) m.Destroy();
        meshes.clear();
    }

private:
    void loadModel(string const& path)
    {
        Assimp::Importer importer;
        const aiScene* scene = importer.ReadFile(path, aiProcess_Triangulate | aiProcess_GenSmoothNormals | aiProcess_FlipUVs);
        if (!scene || scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE || !scene->mRootNode)
        {
            cout << "ERROR::ASSIMP:: " << importer.GetErrorString() << endl;
            return;
        }
        size_t slash = path.find_last_of('/');
        directory = (slash == string::npos) ? string(".") : path.substr(0, slash);

        processNode(scene->mRootNode, scene);
        loaded = true;
    }

    void processNode(aiNode* node, const aiScene* scene)
    {
        for (unsigned int i = 0; i < node->mNumMeshes; i++)
        {
            aiMesh* mesh = scene->mMeshes[node->mMeshes[i]];
            // Ime dela: ime cvora (u OBJ-u to je "o" linija); ako je prazno, ime mesha.
            string name = node->mName.C_Str();
            if (name.empty()) name = mesh->mName.C_Str();
            meshes.push_back(processMesh(mesh, scene, name));
        }
        for (unsigned int i = 0; i < node->mNumChildren; i++)
            processNode(node->mChildren[i], scene);
    }

    Mesh processMesh(aiMesh* mesh, const aiScene* scene, const string& name)
    {
        vector<Vertex> vertices;
        vector<unsigned int> indices;
        vector<Texture> textures;

        for (unsigned int i = 0; i < mesh->mNumVertices; i++)
        {
            Vertex vertex;
            glm::vec3 v;
            v.x = mesh->mVertices[i].x;
            v.y = mesh->mVertices[i].y;
            v.z = mesh->mVertices[i].z;
            vertex.Position = v;
            if (mesh->HasNormals())
            {
                v.x = mesh->mNormals[i].x;
                v.y = mesh->mNormals[i].y;
                v.z = mesh->mNormals[i].z;
                vertex.Normal = v;
            }
            else vertex.Normal = glm::vec3(0, 1, 0);
            if (mesh->mTextureCoords[0])
                vertex.TexCoords = glm::vec2(mesh->mTextureCoords[0][i].x, mesh->mTextureCoords[0][i].y);
            else
                vertex.TexCoords = glm::vec2(0.0f, 0.0f);
            vertices.push_back(vertex);
        }
        for (unsigned int i = 0; i < mesh->mNumFaces; i++)
        {
            aiFace face = mesh->mFaces[i];
            for (unsigned int j = 0; j < face.mNumIndices; j++)
                indices.push_back(face.mIndices[j]);
        }

        aiMaterial* material = scene->mMaterials[mesh->mMaterialIndex];

        // Boje iz MTL-a (Kd, Ks, Ns). Ako ih nema, ostaju podrazumevane vrednosti.
        Material mat;
        aiColor3D c;
        if (material->Get(AI_MATKEY_COLOR_DIFFUSE, c) == AI_SUCCESS) mat.kD = glm::vec3(c.r, c.g, c.b);
        if (material->Get(AI_MATKEY_COLOR_SPECULAR, c) == AI_SUCCESS) mat.kS = glm::vec3(c.r, c.g, c.b);
        float ns;
        if (material->Get(AI_MATKEY_SHININESS, ns) == AI_SUCCESS) mat.shine = ns;

        vector<Texture> diffuseMaps = loadMaterialTextures(material, aiTextureType_DIFFUSE, "uDiffMap");
        textures.insert(textures.end(), diffuseMaps.begin(), diffuseMaps.end());
        vector<Texture> specularMaps = loadMaterialTextures(material, aiTextureType_SPECULAR, "uSpecMap");
        textures.insert(textures.end(), specularMaps.begin(), specularMaps.end());

        return Mesh(vertices, indices, textures, mat, name);
    }

    vector<Texture> loadMaterialTextures(aiMaterial* mat, aiTextureType type, string typeName)
    {
        vector<Texture> textures;
        for (unsigned int i = 0; i < mat->GetTextureCount(type); i++)
        {
            aiString str;
            mat->GetTexture(type, i, &str);
            bool skip = false;
            for (unsigned int j = 0; j < textures_loaded.size(); j++)
            {
                if (std::strcmp(textures_loaded[j].path.data(), str.C_Str()) == 0)
                {
                    textures.push_back(textures_loaded[j]);
                    skip = true;
                    break;
                }
            }
            if (!skip)
            {
                Texture texture;
                texture.id = TextureFromFile(str.C_Str(), this->directory);
                texture.type = typeName;
                texture.path = str.C_Str();
                textures.push_back(texture);
                textures_loaded.push_back(texture);
            }
        }
        return textures;
    }
};

unsigned int TextureFromFile(const char* path, const string& directory, bool gamma)
{
    string filename = string(path);
    filename = directory + '/' + filename;

    unsigned int textureID;
    glGenTextures(1, &textureID);

    int width, height, nrComponents;
    unsigned char* data = stbi_load(filename.c_str(), &width, &height, &nrComponents, 0);
    if (data)
    {
        GLenum format = GL_RGB;
        if (nrComponents == 1) format = GL_RED;
        else if (nrComponents == 3) format = GL_RGB;
        else if (nrComponents == 4) format = GL_RGBA;

        glBindTexture(GL_TEXTURE_2D, textureID);
        glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        stbi_image_free(data);
    }
    else
    {
        std::cout << "Texture failed to load at path: " << path << std::endl;
        stbi_image_free(data);
    }
    return textureID;
}
#endif