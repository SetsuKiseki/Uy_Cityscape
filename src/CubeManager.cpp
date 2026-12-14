#include "CubeManager.h"
#include <cstdio>

static const float MIN_WIDTH  = 0.8f;
static const float MAX_WIDTH  = 6.0f;
static const float MIN_HEIGHT = 0.8f;
static const float MAX_HEIGHT = 6.0f;
static const float MIN_DEPTH  = 0.8f;
static const float MAX_DEPTH  = 6.0f;

static const float BRICK_TILE_SIZE = 3.0f;

// Walls
enum TextureId
{
    TEX_WOOD,
    TEX_BRICK,
    TEX_CONCRETE,
    TEX_GLASS,
    TEX_STOREFRONT,
    TEX_STONE,
    TEX_ROOF,
    TEX_COUNT
};

// Changed from building type to texture definition
struct TextureDef
{
    const char* path;
    float tileSize;
    float r, g, b;
};

// contains the path, then the colour placeholder if the textures don't work
static const TextureDef TEXTURES[] = {
    {"textures/wood.png",       2.0f, 0.60f, 0.40f, 0.20f},
    {"textures/brick.tga",      3.0f, 0.75f, 0.25f, 0.20f},
    {"textures/concrete.png",   3.0f, 0.55f, 0.55f, 0.55f},
    {"textures/skyscraper.png", 6.0f, 0.25f, 0.55f, 0.98f},
    {"textures/storefront.png", 3.0f, 0.90f, 0.75f, 0.30f},
    {"textures/stone.png",      2.0f, 0.70f, 0.65f, 0.55f},
    {"textures/roof.png",       3.0f, 0.30f, 0.30f, 0.35f}
};
static_assert(sizeof(TEXTURES) / sizeof(TEXTURES[0]) == TEX_COUNT, "Textures must have one row per TextureId");

//Building Styles, basically handles which textures goes onto which cubes
//Also yes i do know some of the textures don't match or doesn't fit well but at this point so long as they all look distinct enough
//screw it :teriderp:
struct BuildingStyle
{
    int baseTex, bodyTex, topTex;
    float baseHeight;
    float topHeight;
    float topInset; //top section footprint relative to the body, 1.0 means the same 0.85 means 15% narrower
    float minSize, maxSize;
    float minHeight, maxHeight;
};

static const BuildingStyle STYLES[] =
{ //  base                body        top        baseH topH  inset  footprint   height
    {TEX_STONE,         TEX_WOOD,  TEX_ROOF,     0.4f, 0.5f, 1.00f, 2.5f, 3.8f, 2.5f, 3.5f},  // house
    {TEX_STOREFRONT,    TEX_BRICK, TEX_STONE,    1.2f, 0.4f, 1.00f, 3.5f, 5.0f, 4.0f, 6.5f},  // shop
    {TEX_CONCRETE,      TEX_GLASS, TEX_CONCRETE, 1.0f, 0.6f, 1.00f, 4.0f, 5.8f, 7.0f, 12.0f}, // office
    {TEX_STONE,         TEX_GLASS, TEX_CONCRETE, 1.4f, 1.0f, 0.85f, 4.5f, 6.0f, 12.0f, 22.0f} //tower
};
static const int NUM_STYLES = sizeof(STYLES) / sizeof(STYLES[0]);

// handles the weird sizes where the buildings are slabs and what not
static const float MIN_DEPTH_RATIO = 0.75f;
static const float MAX_DEPTH_RATIO = 1.25f;

// So that the top and bottom don't take up too much space
static const float MAX_BASE_FRACTION = 0.30f;
static const float MAX_TOP_FRACTION = 0.25f;

// the tallest a building can be, taken from the style table so it can't go out of date
static float _tallestBuilding()
{
    float tallest = 0.0f;
    for(int i = 0; i < NUM_STYLES; ++i)
        tallest = wolf::max(tallest, STYLES[i].maxHeight);
    return tallest;
}

// Ground
static const char* GROUND_TEXTURE_PATH = "textures/ground.png";
static const float GROUND_TILE_SIZE = 4.0f;
static const float GROUND_R = 0.35f, GROUND_G = 0.55f, GROUND_B = 0.25f; // green placeholder

// Roads
static const char* ROAD_TEXTURE_PATH = "textures/road.png";
static const float ROAD_R = 0.25f, ROAD_G = 0.25f, ROAD_B = 0.28f; // dark grey placeholder
static const char* INTERSECTION_TEXTURE_PATH = "textures/road_intersection.png";
static const float INTERSECTION_R = 0.40f, INTERSECTION_G = 0.40f, INTERSECTION_B = 0.48f; // light gray placholder
static const float ROAD_WIDTH = 4.0f;
static const float ROAD_CLEARANCE = 0.2f;

// if true the buildings are laid out like a proper city
static const bool STYLE_FOLLOWS_CENTRE = true;
static const float STYLE_JITTER = 0.2f; // boundaries between districts

// helps the textures keep their colour
static const float TINT_MIN = 0.75f;

// Acts like the GMOD missing purple textures
static wolf::Texture* _makeFallbackTexture(float r, float g, float b)
{
    unsigned char data[8 * 8 * 4];
    for(int y = 0; y < 8; ++y)
    {
        for(int x = 0; x < 8; ++x)
        {
            bool light = (((x / 2) + (y / 2)) % 2) == 0;
            float k = light ? 1.0f : 0.4f;
            unsigned char* px = &data[(y * 8 + x) * 4];
            px[0] = (unsigned char)(r * k * 255.0f);
            px[1] = (unsigned char)(g * k * 255.0f);
            px[2] = (unsigned char)(b * k * 255.0f);
            px[3] = 255;
        }
    }
    return wolf::TextureManager::CreateTexture(data, 8, 8, wolf::Texture::FMT_8888);
}

static::wolf::Texture* _loadTexture(const char* path, float r, float g, float b)
{
    wolf::Texture* pTex = nullptr;

    // deals with file errors since wolf doesn't iirc
    FILE* pFile = fopen(path, "rb");
    if(pFile)
    {
        fclose(pFile);
        pTex = wolf::TextureManager::CreateTexture(path);
    }
    else
    {
        printf("CubeManager: '%s' not found, using placeholder\n", path);
        pTex = _makeFallbackTexture(r, g, b);
    }

    pTex->SetWrapMode(wolf::Texture::WM_Repeat);
    return pTex;
}

// picks the building style depending on how close it is to the centre of the city 1 = dead centre, 0 = far into the corner
static int _pickStyle(float centrality)
{
    if(!STYLE_FOLLOWS_CENTRE)
        return (int)wolf::randFloat(0.0f, (float)NUM_STYLES - 0.001f);
    
    float t = centrality + wolf::randFloat(-STYLE_JITTER, STYLE_JITTER);
    if(t < 0.0f) t = 0.0f;
    if(t > 0.999f) t = 0.999f;

    return (int)(t * NUM_STYLES);
}

// fills in the section of a cube
static void _setSection(Cube& section, int textureId, const glm::vec3& position, const glm::vec3& scale, const glm::vec4& color)
{
    section.setPosition(position);
    section.setScale(scale);
    section.setColor(color);
    section.setTextureId(textureId);
}

CubeManager::CubeManager()
{
    // The program comes first, mesh asks where its attributes are
    m_program = wolf::LoadShaders("data/cube.vsh", "data/cube.fsh");
    if(!m_program)
        printf("CubeManager failed to load cube shaders\n");
    else
    {
        m_locTransformed = glGetUniformLocation(m_program, "transformed");
        m_locColor = glGetUniformLocation(m_program, "u_color");
        m_locScale = glGetUniformLocation(m_program, "u_scale");
        m_locTileSize = glGetUniformLocation(m_program, "u_tileSize");
        m_locNormalMatrix = glGetUniformLocation(m_program, "u_normalMatrix");
        m_locLightDir = glGetUniformLocation(m_program, "u_lightDir");
        m_locLightColor = glGetUniformLocation(m_program, "u_lightColor");
        m_locAmbient = glGetUniformLocation(m_program, "u_ambientLight");

        glUseProgram(m_program);
        glUniform1i(glGetUniformLocation(m_program, "tex"), 0);
    }

    m_pMesh = new CubeMesh(m_program);

    // Textures
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    for(int i = 0; i < TEX_COUNT; ++i)
    {
        const TextureDef& def = TEXTURES[i];
        m_buildingTextures.push_back(_loadTexture(def.path, def.r, def.g, def.b));
    }
    m_pGroundTexture = _loadTexture(GROUND_TEXTURE_PATH, GROUND_R, GROUND_G, GROUND_B);
    m_pRoadTexture = _loadTexture(ROAD_TEXTURE_PATH, ROAD_R, ROAD_G, ROAD_B);
    m_pIntersectionTexture = _loadTexture(INTERSECTION_TEXTURE_PATH, INTERSECTION_R, INTERSECTION_G, INTERSECTION_B);
}

CubeManager::~CubeManager()
{
    clear();
    for(wolf::Texture* pTex : m_buildingTextures)
        wolf::TextureManager::DestroyTexture(pTex);

    wolf::TextureManager::DestroyTexture(m_pGroundTexture);
    wolf::TextureManager::DestroyTexture(m_pRoadTexture);
    wolf::TextureManager::DestroyTexture(m_pIntersectionTexture);
    delete m_pMesh;
    glDeleteProgram(m_program);
}

void CubeManager::clear()
{
    m_buildings.clear();

    delete m_pGround;
    m_pGround = nullptr;

    delete m_pRoad;
    m_pRoad = nullptr;
}

void CubeManager::buildCity(int columns, int rows, float spacing)
{
    clear();

    const float groundWidth = columns * spacing + 2.0f * spacing;
    const float groundDepth = rows * spacing + 2.0f * spacing;

    m_pGround = new Plane(0);
    m_pGround -> setScale(glm::vec3(groundWidth, 1.0f, groundDepth));
    m_pGround -> setColor(1.0f, 1.0f, 1.0f);
    m_pGround -> setTileSize(GROUND_TILE_SIZE);

    m_columns = columns;
    m_rows = rows;
    m_spacing = spacing;

    // Roads
    const float maxFootprint = wolf::max(wolf::min(MAX_WIDTH, spacing * 0.9f), wolf::min(MAX_DEPTH, spacing * 0.9f));
    const float gap = spacing - maxFootprint - 2.0f * ROAD_CLEARANCE;
    m_roadWidth = wolf::min(ROAD_WIDTH, gap);
    if(m_roadWidth < 0.5f) m_roadWidth = 0.0f; // just get rid of the road if the gap's to small

    if(m_roadWidth > 0.0f)
    {
        m_pRoad = new Plane(0);
        m_pRoad -> setColor(1.0f, 1.0f, 1.0f);
        m_pRoad -> setTileSize(m_roadWidth);
    }

    // one cube per grid cell, and randomize handles the rest
    m_buildings.assign(columns * rows, Building());
    randomize();

    m_boundsMin = glm::vec3(
                    -groundWidth / 2.0f,
                    0.0f,
                    -groundDepth / 2.0f);
    m_boundsMax = glm::vec3(
                    groundWidth / 2.0f,
                    _tallestBuilding(),
                    groundDepth / 2.0f);
}

void CubeManager::randomize()
{
    // Prevents buildings from touching neighbours
    const float maxWidth = wolf::min(MAX_WIDTH, m_spacing * 0.9f);
    const float maxDepth = wolf::min(MAX_DEPTH, m_spacing * 0.9f);

    for(int i = 0; i < m_buildings.size(); ++i)
    {
        // turns list index into grid cell coordinates
        int col = i % m_columns;
        int row = i / m_columns;

        float x = (col - (m_columns - 1) / 2.0f) * m_spacing;
        float z = (row - (m_rows - 1) / 2.0f) * m_spacing;

        // checks how 'central' the cell is if that makes sense -1 is one edge and 1 is the other
        float dx = (m_columns > 1) ? (col - (m_columns - 1) / 2.0f) / ((m_columns - 1) / 2.0f) : 0.0f;
        float dz = (m_rows > 1) ? (row - (m_rows - 1) / 2.0f) / ((m_rows - 1) / 2.0f) : 0.0f;
        float centrality = 1.0f -sqrt(dx * dx + dz * dz) / sqrt(2.0f);
        
        Building& building = m_buildings[i];
        building.styleId = _pickStyle(centrality);
        const BuildingStyle& style = STYLES[building.styleId];

        // TODO: cant really be bothered to but because it's split into cubes, some of the textures when repeating
        // don't align well.
        float width = wolf::randFloat(style.minSize, style.maxSize);
        float height = wolf::randFloat(style.minHeight, style.maxHeight);
        float depth = width * wolf::randFloat(MIN_DEPTH_RATIO, MAX_DEPTH_RATIO);

        // keeps depth within the style's footprint range as well as not going past the road's max
        depth = wolf::max(style.minSize, wolf::min(depth, style.maxSize));
        width = wolf::min(width, maxWidth);
        depth = wolf::min(depth, maxDepth);

        // splits the height
        float baseH = wolf::min(style.baseHeight, height * MAX_BASE_FRACTION);
        float topH = wolf::min(style.topHeight, height * MAX_TOP_FRACTION);
        float bodyH = height - baseH - topH;

        // changed the random colors into a single gray one
        float shade = wolf::randFloat(TINT_MIN, 1.0f);
        glm::vec4 tint(shade, shade, shade, 1.0f);

        // sections are centre at their own, well middle. body sits on base and top sits on body
        float baseY = baseH / 2.0f;
        float bodyY = baseH + bodyH / 2.0f;
        float topY = baseH + bodyH + topH / 2.0f;

        _setSection(building.sections[Building::BASE], style.baseTex,
                    glm::vec3(x, baseY, z), glm::vec3(width, baseH, depth), tint);
        _setSection(building.sections[Building::BODY], style.bodyTex,
                    glm::vec3(x, bodyY, z), glm::vec3(width, bodyH, depth), tint);
        _setSection(building.sections[Building::TOP], style.topTex,
                    glm::vec3(x, topY, z), glm::vec3(width * style.topInset, topH, depth * style.topInset), tint);
    }
}

void CubeManager::update(float dt)
{
    for(Building& building : m_buildings)
        building.update(dt);
}

void CubeManager::render(const glm::mat4& view, const glm::mat4& proj)
{
    m_pGroundTexture->Bind(0);

    // the ground and roads get the same light as the buildings
    if(m_pGround)
        m_pGround -> render(view, proj, m_light);

    _renderRoads(view, proj);

    glUseProgram(m_program);
    m_pMesh->bind(); // once for all cubes

    // the light is identical for every cube so it's uploaded once per frame here
    // instead of per cube. The direction is normalized here so the shader can use it as is
    glUniform3fv(m_locLightDir, 1, glm::value_ptr(glm::normalize(m_light.direction)));
    glUniform3fv(m_locLightColor, 1, glm::value_ptr(m_light.color));
    glUniform3fv(m_locAmbient, 1, glm::value_ptr(m_light.ambient));

    const glm::mat4 viewProj = proj * view;

    for(int tex = 0; tex < TEX_COUNT; ++tex)
    {
        m_buildingTextures[tex] -> Bind(0);
        glUniform1f(m_locTileSize, TEXTURES[tex].tileSize);
        for(const Building& building : m_buildings)
        {
            for(int s = 0; s < Building::SECTION_COUNT; ++s)
            {
                const Cube& section = building.sections[s];
                if(section.getTextureId() != tex)
                    continue;
            
                const glm::mat4 world = section.getWorldMatrix();
                glm::mat4 transformed = viewProj * world;

                // lighting matrix
                glm::mat3 normalMatrix = glm::transpose(glm::inverse(glm::mat3(world)));
                glUniformMatrix3fv(
                    m_locNormalMatrix,
                    1,
                    GL_FALSE,
                    glm::value_ptr(normalMatrix)
                );

                glUniformMatrix4fv(
                    m_locTransformed,
                    1,
                    GL_FALSE,
                    glm::value_ptr(transformed)
                );
                glUniform4fv(
                    m_locColor,
                    1,
                    glm::value_ptr(section.getColor())
                );
                // This cube's scale
                glUniform3fv(
                    m_locScale,
                    1,
                    glm::value_ptr(section.getScale())
                );

            m_pMesh->draw();
            }
        }
    }
}

void CubeManager::_renderRoads(const glm::mat4& view, const glm::mat4& proj)
{
    if(!m_pRoad) return;

    const float w = m_roadWidth;
    const float cityWidth = m_columns * m_spacing; // along x
    const float cityDepth = m_rows * m_spacing; // along z

    // the roads lie on y=0 so this deals with the z-fighting
    // makes it so that everything drawn is nudged closer to the camer in the depth buffer
    // negative means nudge it closer
    glEnable(GL_POLYGON_OFFSET_FILL);

    // Roads along the z-axis
    m_pRoadTexture -> Bind(0);
    glPolygonOffset(-1.0f, -1.0f);
    m_pRoad -> setRotationY(MATH_PI / 2.0f);
    m_pRoad -> setScale(glm::vec3(cityDepth + w, 1.0f, w));
    for(int j = 0; j <= m_columns; ++j)
    {
        float x = (j - m_columns / 2.0f) * m_spacing;
        m_pRoad -> setPosition(glm::vec3(x, 0.0f, 0.0f));
        m_pRoad -> render(view, proj, m_light);
    }

    // Roads along the x-axis
    glPolygonOffset(-2.0f, -2.0f);
    m_pRoad -> setRotationY(0.0f);
    m_pRoad -> setScale(glm::vec3(cityWidth + w, 1.0f, w));
    for(int k = 0; k <= m_rows; ++k)
    {
        float z = (k - m_rows / 2.0f) * m_spacing;
        m_pRoad -> setPosition(glm::vec3(0.0f, 0.0f, z));
        m_pRoad -> render(view, proj, m_light);
    }

    // Intersections
    m_pIntersectionTexture -> Bind(0);
    glPolygonOffset(-3.0f, -3.0f);
    m_pRoad -> setRotationY(0.0f);
    m_pRoad -> setScale(glm::vec3(w, 1.0f, w));
    for(int k = 0; k <= m_rows; ++k)
    {
        for(int j = 0; j <= m_columns; ++j)
        {
            float x = (j - m_columns / 2.0f) * m_spacing;
            float z = (k - m_rows / 2.0f) * m_spacing;
            m_pRoad -> setPosition(glm::vec3(x, 0.0f, z));
            m_pRoad -> render(view, proj, m_light);
        }
    }

    glDisable(GL_POLYGON_OFFSET_FILL);
}