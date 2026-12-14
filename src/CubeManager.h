#pragma once
#include <vector>
#include "../wolf/wolf.h"
#include "Cube.h"
#include "Building.h"
#include "CubeMesh.h"
#include "Plane.h"
#include "Light.h"

// Owns the city i.e. the cubes, the ground, the cube shader and the shared cube mesh.
class CubeManager
{
public:
    CubeManager();
    ~CubeManager();

    CubeManager(const CubeManager&) = delete;
    CubeManager& operator = (const CubeManager&) = delete;

    void buildCity(int columns, int rows, float spacing);
    void randomize();
    void clear();
    void update(float dt);
    void render(const glm::mat4& view, const glm::mat4& proj);

    int getBuildingCount() const {return (int)m_buildings.size();}

    // The city's sun it takes effect on the next render(), so it can be changed every frame
    void setLight(const DirectionalLight& light) {m_light = light;}
    const DirectionalLight& getLight() const {return m_light;}

    const glm::vec3& getBoundsMin() const {return m_boundsMin;}
    const glm::vec3& getBoundsMax() const {return m_boundsMax;}

private:
    void _renderRoads(const glm::mat4& view, const glm::mat4& proj);

    std::vector<Building> m_buildings;
    int m_columns = 0;
    int m_rows = 0;
    float m_spacing = 0.0f;
    Plane* m_pGround = nullptr;

    // Roads, uses the Plane code to make the roads
    Plane* m_pRoad = nullptr;
    float m_roadWidth = 0.0f;
    wolf::Texture* m_pRoadTexture = nullptr;
    wolf::Texture* m_pIntersectionTexture = nullptr;

    // How the cubes are drawn. The shape (mesh) and the shader program with its uniform locations
    CubeMesh* m_pMesh = nullptr;
    std::vector<wolf::Texture*> m_buildingTextures; // contains Ids of different textures that can be used by any of the cubes
    wolf::Texture* m_pGroundTexture = nullptr;
    GLuint m_program = 0;
    GLint  m_locTransformed = -1;
    GLint  m_locColor = -1;
    GLint  m_locScale = -1;
    GLint  m_locTileSize = -1;
    GLint  m_locNormalMatrix = -1;
    GLint  m_locLightDir = -1; 
    GLint  m_locLightColor = -1; 
    GLint  m_locAmbient = -1;

    DirectionalLight m_light; // the city's sun used by the cubes and the planes

    glm::vec3 m_boundsMin = glm::vec3(0.0f);
    glm::vec3 m_boundsMax = glm::vec3(0.0f);
};