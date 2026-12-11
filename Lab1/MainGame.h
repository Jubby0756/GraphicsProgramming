#pragma once
#include <SDL\SDL.h>
#include <GL\glew.h>
#include <vector>
#include "Display.h"
#include "Shader.h"
#include "Camera.h"
#include "Mesh.h"
#include "transform.h"
#include "SkyBox.h"
#include "Texture.h"
#include "UIRenderer.h"
#include "Portal.h"
#include "Framebuffer.h"

//        (\     /)
//         \\___//
//        (=' . '=)
//         (")_(")


#pragma region enums + structures

enum class GameState { PLAY, EXIT };

enum class DrawMode
{
    //switches bwteen CPU + GPU object updtaes 
    CPU_UPDATE = 1,
    COMPUTE_MOVE = 2
};

struct CameraData
{
    //cameraData shared between the shaders using a uniform buffer, padding required to match layout
    glm::mat4 view;
    glm::mat4 projection;
    glm::vec3 position;
    float pad;
};

static_assert(sizeof(CameraData) == 144, "camera data doesnt match std140 (camera block)");//makes sure cpu struct matches gpus buffer size

struct PortalData
{
    //each portal needs theyre own camera + framebuffer
    Portal portal;
    Framebuffer framebuffer;
    Camera camera;
    bool framebufferReady = false;
};

struct ObjectProperties 
{
    //keeps indivisual scale + rotation properties fro each asteroid
    float scale;
    float rotationSpeed;
    float rotationOffset;
    glm::vec3 rotationAxis;
};

#pragma endregion


class MainGame
{
public:

///////// PUBLIC ///////////////////


#pragma region constructor + destructor

    MainGame();
    ~MainGame();

#pragma endregion


#pragma region applications entry point

    void run(bool benchmark, int startCount);

#pragma endregion


private:

///////// PRIVATE ///////////////////


#pragma region init

    void initSystems();
    void initGpuBuffers();//allocates buffers for camera data + instanced objecst
    void initPortals();//initPortals and their framebuffers
    void initExplosionNoise();//inits the explosion noise texture on the gpu 

#pragma endregion


#pragma region grids + setMode

    //calcs dimensions of the object grid
    float gridExtent() const;
    int gridSide() const;
    //resets object layout when instance count changes
    void layoutGrid();
    //switchs between cpu and compute shader updates
    void setMode(DrawMode newMode);

#pragma endregion


#pragma region camera

    void placeCamera();
    void updateCameraMovement();
    //updates shared camera uniform buffer fot the CURRENT viewpoint
    void updateCameraBuffer(const Camera& camera);

#pragma endregion


#pragma region portal calculations

    //updates each portals camera
    void updatePortalCameras();
    //calc transformation from one portal to the other 
    glm::mat4 calculateLinkedTransform(const glm::mat4& inverseEntrance, const glm::mat4& exitTransform) const;
    //detects when camera crossses the portal
    void checkPortalTeleportation(const glm::vec3& previousPosition);
    //used to adjust projection matrix to clip any unwanted geometry at the portals exit
    glm::mat4 calculateObliqueProjection(const Camera& camera, const glm::mat4& exitTransform) const;

#pragma endregion


#pragma region process input 

    void processInput();

#pragma endregion


#pragma region CPU object updates

    //generates + caches individual asteroid properties
    void initialiseObjectProperties();
    //the update + upload for cpu generated transformation matrices
    void updateTransforms();
    void uploadTransforms();
    //calcs movement and transform
    void updateObjectMovement(int index, float noiseTime, float halfSide);
    void updateObjectMatrix(int index);

#pragma endregion


#pragma region orbital movement

    void updateOrbitalSpaceship();

#pragma endregion


#pragma region GPU updates (dispatchMove)

    void dispatchMove();//compute shader to update movement + model matrices on the gpu

#pragma endregion


#pragma region draw (rendering objects)

    //indivisual rendering technqiues
    void drawInstanced();
    void drawExplosion(const Camera& camera);
    void drawReflection(const Camera& camera);
    void drawSpaceship(const Camera& camera);
    //shared scene rendeirng for cameras
    void renderScene(Camera& camera, bool renderPortals);
    //renders linked viewpoints to their framebuffers
    void renderPortalViews();
    //draw portals :0
    void drawPortals(const Camera& camera);

#pragma endregion


#pragma region timer

    //gpu timestamp, used to measure rendreing + compute performance
    void beginTimer(const GLuint* queries);
    double readTimer(const GLuint* queries);
    void endTimer();
    //records frame timings plus the reset collected benchmark results
    void recordFrameTime();
    void resetTimingStatistics();

#pragma endregion


#pragma region game l00p

    void gameLoop();
    void drawGame();

#pragma endregion


#pragma region core game system

    Display _gameDisplay;
    GameState _gameState;
    //ateroid
    Mesh mesh1;
    Texture asteroidTexture;
    Camera myCamera;
    //shaders used for instanced rendering + gpu movements
    Shader instancedShader;
    Shader moveShader;


    Skybox skybox;

#pragma endregion


#pragma region EXPLOSION

    //geometry shader
    Shader explosionShader;
    Mesh explosionMesh;
    Texture explosionTexture;
    Transform explosionTransform;
    //noise
    Shader explosionNoiseShader;
    GLuint explosionNoiseTexture = 0;
    static constexpr int EXPLOSION_NOISE_SIZE = 256;
    bool useExplosionNoise = true;
    float explosionNoiseStrength = 0.8f;
    bool explosionBackfaceCulling = false;

#pragma endregion


#pragma region reflection

    Shader reflectionShader;
    Texture reflectionTexture;
    Transform reflectionTransform;
    Mesh reflectionMesh;

#pragma endregion


#pragma region spaceship

    Mesh spaceshipMesh;
    Texture spaceshipTexture;
    Transform spaceshipTransform;

#pragma endregion


#pragma region graphical effect visibility BOOl

    bool showExplosion = true;
    bool showReflection = true;
    bool showInstances = true;
    bool showPortal = true;
    bool showUI = false;

#pragma endregion


#pragma region portal

    //2 portals linkeddd
    static constexpr int PORTAL_COUNT = 2;
    //stores rendering resources
    PortalData portals[PORTAL_COUNT];

#pragma endregion


#pragma region uiRenderer

    UIRenderer uiRenderer;

#pragma endregion


#pragma region benchmark + gridsSize

    //behcnmark settings & the consoles output tracking
    bool benchmark;
    int printsThisMode;
    //current update mode and no of instanced objects
    DrawMode mode;
    int objectCount;
    //cached gridsSize
    int gridsSize;

#pragma endregion


#pragma region objecst dAtA

    //vec4 to keep buffer alignment
    std::vector<glm::vec4> positions;
    std::vector<glm::vec4> velocities;
    //mat4 generated during cpus update
    std::vector<glm::mat4> transforms;
    //
    std::vector<ObjectProperties> objectProperties;

#pragma endregion


#pragma region cached compute uniform locations

    //cache uniform locations to avoid unecessary lookups every frame
    GLint moveTimeLoc;
    GLint moveDtLoc;
    GLint moveCountLoc;
    GLint moveHalfSideLoc;
    GLint moveBoxHeightLoc;
    //additional unifoorms for the benchmark + asteroid
    GLint moveBenchmarkLoc = -1;
    GLint moveBeltInnerRadiusLoc = -1;
    GLint moveBeltOuterRadiusLoc = -1;
    GLint moveBeltHeightLoc = -1;

#pragma endregion


#pragma region gpu buffers

    GLuint cameraUBO;      //binding 0
    GLuint modelSSBO;      //binding 2
    GLuint positionSSBO;   //binding 3
    GLuint velocitySSBO;   //binding 4

#pragma endregion


#pragma region performance timing

    unsigned int frameIndex;
    GLuint computeTimer[2];
    GLuint drawTimer[2];
    Uint64 frameStart;
    double updateMsTotal;
    double submitMsTotal;
    double computeMsTotal;
    double drawMsTotal;
    double frameMsTotal;
    int framesTimed;
    int gpuSamples = 0;
    int frameSamples = 0;

#pragma endregion


#pragma region frames timing

    float counter;         //seconds since start
    float deltaSeconds;    //prev frame duration

#pragma endregion
};
