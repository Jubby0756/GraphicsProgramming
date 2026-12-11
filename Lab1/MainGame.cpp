#include "MainGame.h"
#include "Camera.h"
#include <iostream>
#include <cmath>
#include <cstdint>

//               /\___/\
//              (=^ . ^=)  
//               (") (")_/


#pragma region constants

//lab 9
static const int START_OBJECT_COUNT = 1000;
static const int MIN_OBJECT_COUNT = 100;
static const int MAX_OBJECT_COUNT = 1000000;//immutable storage cant grow so allocates the max capacity
static const float GRID_SPACING = 2.0f;
static const float OBJECT_SCALE = 0.6f;//same as move.comp
static const int FRAMES_PER_TIMING_PRINT = 60;
static const GLuint CAMERA_BINDING = 0;
static const GLuint MODEL_BINDING = 2;
static const GLuint POSITION_BINDING = 3;
static const GLuint VELOCITY_BINDING = 4;
static const int LOCAL_SIZE = 64;
static const float BOX_HEIGHT = 40.0f;
static const float MIN_SPEED = 2.0f;
static const float MAX_SPEED = 6.0f;
static const unsigned int RANDOM_SEED = 12345u;
static const unsigned int LCG_MULTIPLIER = 1664525u;
static const unsigned int LCG_INCREMENT = 1013904223u;
static const float MIN_CAMERA_EXTENT = 200.0f;
static const float CAMERA_HEIGHT_PER_EXTENT = 0.35f;
static const float CAMERA_BACK_PER_EXTENT = 0.75f;
static const float CAMERA_FOV = 70.0f;
static const float CAMERA_FAR = 5000.0f;
static const float MOUSE_SENSITIVITY = 0.002f;

//my additions :p
// 
//free movin camera plus sprint speed
static constexpr float CAMERA_MOVE_SPEED = 60.0f;
static constexpr float CAMERA_SPRINT_SPEED = 180.0f;

//the procedural movement noise shared between cpu + gpus updates
static constexpr float NOISE_FREQUENCY = 0.35f;
static constexpr float NOISE_STRENGTH = 4.0f;

//defines boundaries of asteroid ring
static constexpr float BELT_INNER_RADIUS = 65.0f;
static constexpr float BELT_OUTER_RADIUS = 110.0f;
static constexpr float BELT_HEIGHT = 20.0f;

//portals w and h + offsets
static constexpr float PORTAL_WIDTH = 20.0f;
static constexpr float PORTAL_HEIGHT = 30.0f;
static constexpr float PORTAL_EXIT_OFFSET = 0.1f;
static constexpr float PORTAL_CLIP_OFFSET = 0.05f;

//w and h of the portals framebuffers textures
static constexpr int PORTAL_TEXTURE_WIDTH = 1280;
static constexpr int PORTAL_TEXTURE_HEIGHT = 720;

//controls the geometries shader EXPLOSION
static constexpr float EXPLOSION_MAGNITUDE = 8.0f;
static constexpr float EXPLOSION_SPEED = 1.0f;

//this controls the blend ive created between the surface texture +the cube map reflection
static constexpr float REFLECTION_STRENGTH = 0.5f;

//spaceship
static constexpr float SPACESHIP_ORBIT_RADIUS = 55.0f;
static constexpr float SPACESHIP_ORBIT_HEIGHT = 15.0f;
static constexpr float SPACESHIP_ORBIT_SPEED = 0.25f;
static constexpr float SPACESHIP_ROTATION_SPEED = 0.8f;

#pragma endregion

#pragma region random generating 
// 0 up to just under 1. Top 24 bits, the low bits of an LCG are poor.
static float nextRandom01(unsigned int& state)
{
	state = state * LCG_MULTIPLIER + LCG_INCREMENT;
	return (float)(state >> 8) / 16777216.0f;
}

static float nextVelocityComponent(unsigned int& state)
{
	float speed = MIN_SPEED + (MAX_SPEED - MIN_SPEED) * nextRandom01(state);
	if (nextRandom01(state) < 0.5f)
		speed = -speed;
	return speed;
}

#pragma endregion 

#pragma region constructor + deconstructor

MainGame::MainGame()
{
	_gameState = GameState::PLAY;
	benchmark = false;
	printsThisMode = 0;
	mode = DrawMode::CPU_UPDATE;
	objectCount = START_OBJECT_COUNT;
	gridsSize = 0; //newneww cached grid size, avoids any repeated cals :D
	moveTimeLoc = moveDtLoc = moveCountLoc = moveHalfSideLoc = moveBoxHeightLoc = -1;
	cameraUBO = 0;
	modelSSBO = 0;
	positionSSBO = 0;
	velocitySSBO = 0;
	frameIndex = 0;
	computeTimer[0] = computeTimer[1] = 0;
	drawTimer[0] = drawTimer[1] = 0;
	frameStart = 0;
	updateMsTotal = submitMsTotal = computeMsTotal = drawMsTotal = frameMsTotal = 0.0;
	framesTimed = 0;
	counter = 0.0f;
	deltaSeconds = 0.0f;
}

MainGame::~MainGame()
{
	glDeleteQueries(2, computeTimer);
	glDeleteQueries(2, drawTimer);
	glDeleteBuffers(1, &velocitySSBO);
	glDeleteBuffers(1, &positionSSBO);
	glDeleteBuffers(1, &modelSSBO);
	glDeleteBuffers(1, &cameraUBO);

	//release explosion noise texture
	glDeleteTextures(1, &explosionNoiseTexture);
}

#pragma endregion

#pragma region initialise

void MainGame::run(bool bench, int startCount)
{
	benchmark = bench;
	if (startCount >= MIN_OBJECT_COUNT && startCount <= MAX_OBJECT_COUNT)
		objectCount = startCount;
	initSystems();
	gameLoop();
}

void MainGame::initSystems()
{
	_gameDisplay.initDisplay();

	uiRenderer.init(_gameDisplay.getWidth(), _gameDisplay.getHeight());

	if (!benchmark)
		SDL_SetRelativeMouseMode(SDL_TRUE);

	mesh1.loadModel("..\\res\\asteroid.obj");//swapped ball to asteroid
	asteroidTexture.init("..\\res\\ateroid.png");
	reflectionMesh.loadModel("..\\res\\ball.obj");
	instancedShader.init("..\\res\\instanced.vert", "..\\res\\object.frag");

	//EXPLOSION TIME
	explosionMesh.loadModel("..\\res\\rick.obj");
	explosionShader.initGeo("../res/shaderGeoText.vert", "../res/shaderGeoText.geom", "../res/shaderGeoText.frag");
	explosionTexture.init("..\\res\\rickTexture.png");

	//generate explosion noise texture
	if (!benchmark)
	{
		initExplosionNoise();
	}

	reflectionShader.init("../res/shaderReflection.vert", "../res/shaderReflection.frag");

	reflectionTexture.init("../res/bricks.jpg");//mamamaamam

	//spaceships resources
	spaceshipMesh.loadModel("..\\res\\space_ship_applied.obj");
	spaceshipTexture.init("..\\res\\spaceshipTexture.png");

	//initialise the linked portals
	if (!benchmark)
	{
		initPortals();
	}

	//new
	glm::vec3 explosionPosition(-20.0f, 15.0f, 0.0f);
	glm::vec3 explosionScale(8.5f, 8.5f, 8.5f);
	explosionTransform.SetPos(explosionPosition);
	explosionTransform.SetScale(explosionScale);

	glm::vec3 reflectionPosition(20.0f, 15.0f, 0.0f);
	glm::vec3 reflectionScale(8.5f, 8.5f, 8.5f);
	reflectionTransform.SetPos(reflectionPosition);
	reflectionTransform.SetScale(reflectionScale);

	glm::vec3 spaceshipPos(0.0f, 15.0f, 0.0f);
	glm::vec3 spaceshipScale(5.0f, 5.0f, 5.0f);
	spaceshipTransform.SetPos(spaceshipPos);
	spaceshipTransform.SetScale(spaceshipScale);

	moveShader.initCompute("..\\res\\move.comp");
	moveTimeLoc = glGetUniformLocation(moveShader.getID(), "time");
	moveDtLoc = glGetUniformLocation(moveShader.getID(), "dt");
	moveCountLoc = glGetUniformLocation(moveShader.getID(), "objectCount");
	moveHalfSideLoc = glGetUniformLocation(moveShader.getID(), "halfSide");
	moveBoxHeightLoc = glGetUniformLocation(moveShader.getID(), "boxHeight");
	//asteroid ring/belts movement uniforms
	moveBenchmarkLoc = glGetUniformLocation(moveShader.getID(), "benchmark");
	moveBeltInnerRadiusLoc = glGetUniformLocation(moveShader.getID(), "beltInnerRadius");
	moveBeltOuterRadiusLoc = glGetUniformLocation(moveShader.getID(), "beltOuterRadius");
	moveBeltHeightLoc = glGetUniformLocation(moveShader.getID(), "beltHeight");

	std::vector<std::string> faces
	{
		"..\\res\\skybox\\right.png",
		"..\\res\\skybox\\left.png",
		"..\\res\\skybox\\top.png",
		"..\\res\\skybox\\bot.png",
		"..\\res\\skybox\\front.png",
		"..\\res\\skybox\\back.png"
	};
	skybox.init(faces);

	initGpuBuffers();   // before layoutGrid, which uploads into them
	layoutGrid();
	placeCamera();


//lab9 debug for  build configuration + control info 
#ifdef _DEBUG
	std::cout << "DEBUG build: the CPU matrix loop is ~100x slower than Release. Measure in Release." << std::endl;
#else
	std::cout << "Release build" << std::endl;
#endif
	std::cout << "keys: 1 cpu update  2 compute move\n"
	          << "      up / down: object count x10 / /10, from " << MIN_OBJECT_COUNT << " to " << MAX_OBJECT_COUNT
	          << " (starting at " << objectCount << ")" << std::endl;
}

#pragma endregion

#pragma region explosion noise generation

//generate procedural noise texture on gpu (for the EXPLOSION EFFECT)
void MainGame::initExplosionNoise()
{
	//init the compute shader
	explosionNoiseShader.initCompute("../res/explosionNoise.comp");

	//disables noise effect IF shader fails to link XX
	GLint linked = GL_FALSE;
	glGetProgramiv(explosionNoiseShader.getID(), GL_LINK_STATUS, &linked);


	if (linked != GL_TRUE)
	{
		useExplosionNoise = false;
		std::cerr << "explosion noise shader failed to link up :(((((" << std::endl;
		return;
	}

	//makes a single channel fp texture to keep the noise values
	glCreateTextures(GL_TEXTURE_2D, 1, &explosionNoiseTexture);

	//assigns immutable texture storage
	glTextureStorage2D(explosionNoiseTexture, 1, GL_R32F, EXPLOSION_NOISE_SIZE,EXPLOSION_NOISE_SIZE);

	//sets up texture sampling without interpolation OR wrapping
	glTextureParameteri(explosionNoiseTexture, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTextureParameteri(explosionNoiseTexture, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTextureParameteri(explosionNoiseTexture, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTextureParameteri(explosionNoiseTexture, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

	//lets compute shader to write straight into texture
	glBindImageTexture(0, explosionNoiseTexture, 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_R32F);
	explosionNoiseShader.Bind();

	//gathers workgroup count to cover the texture
	constexpr int WORKGROUP_SIZE = 16;
	const GLuint groups = (EXPLOSION_NOISE_SIZE + WORKGROUP_SIZE - 1) / WORKGROUP_SIZE;

	//makes procedural noise no on gpu
	glDispatchCompute(groups, groups, 1);

	//makes sure the gpu writes are in fact visible before sampling the texture
	glMemoryBarrier(GL_TEXTURE_FETCH_BARRIER_BIT);

	//unbinds writable image after generating
	glBindImageTexture(0, 0, 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_R32F);
	std::cout << "Explosion noise texture generated." << std::endl;
}

#pragma endregion

#pragma region init portal

void MainGame::initPortals()
{
	const glm::vec3 portalScale(PORTAL_WIDTH, PORTAL_HEIGHT, 1.0f);

	//position of portals
	const glm::vec3 portalPositions[PORTAL_COUNT] =
	{
		glm::vec3(-40.0f, 20.0f, 0.0f),
		glm::vec3(40.0f, 20.0f, 0.0f)
	};

	//init each portal + rendering resources
	for (int i = 0; i < PORTAL_COUNT; i++)
	{
		PortalData& data = portals[i];
		data.portal.init(portalPositions[i], glm::vec3(0.0f), portalScale);
		data.framebufferReady = data.framebuffer.init(PORTAL_TEXTURE_WIDTH, PORTAL_TEXTURE_HEIGHT);
		//pinpoints the other portal
		const int linkedIndex = (i + 1) % PORTAL_COUNT;
		const glm::vec3 linkedPosition = portalPositions[linkedIndex];
		//positions camera near the other portal
		data.camera.initCamera(
			linkedPosition + glm::vec3(0.0f, 10.0f, -40.0f),
			glm::radians(CAMERA_FOV),
			static_cast<float>(PORTAL_TEXTURE_WIDTH) / PORTAL_TEXTURE_HEIGHT,
			0.1f,
			CAMERA_FAR);

		data.camera.setLook(linkedPosition + glm::vec3(0.0f, 0.0f, 40.0f));
	}
}

#pragma endregion

#pragma region camera

//the grids w in worlds units (never <less> than MIN_CAMERA_EXTENT)
float MainGame::gridExtent()const
{
	float extent = gridSide() * GRID_SPACING;
	if (extent < MIN_CAMERA_EXTENT)
		extent = MIN_CAMERA_EXTENT;
	return extent;
}

void MainGame::placeCamera()
{
	float extent = gridExtent();
	myCamera.initCamera(glm::vec3(0.0f, extent * CAMERA_HEIGHT_PER_EXTENT, -extent * CAMERA_BACK_PER_EXTENT),
	glm::radians(CAMERA_FOV), (float)_gameDisplay.getWidth() / _gameDisplay.getHeight(), 0.1f, CAMERA_FAR);
	myCamera.setLook(glm::vec3(0.0f, 0.0f, 0.0f));
}

#pragma endregion

#pragma region portals camera + teleportation

glm::mat4 MainGame::calculateLinkedTransform(const glm::mat4& inverseEntrance, const glm::mat4& exitTransform) const
{
	const glm::mat4 portalRotation = glm::rotate(glm::radians(180.0f), glm::vec3(0.0f, 1.0f, 0.0f));
	return exitTransform * portalRotation * inverseEntrance;
}

//this updates each portal camera relative to the main one
void MainGame::updatePortalCameras()
{
	for (int i = 0; i < PORTAL_COUNT; i++)
	{
		const int linkedIndex = (i + 1) % PORTAL_COUNT;
		//retrieves entrance + exit trasnforms
		const glm::mat4 entrance = portals[i].portal.getRigidTransform();
		const glm::mat4 exit =portals[linkedIndex].portal.getRigidTransform();
		const glm::mat4 linkedTransform = calculateLinkedTransform(glm::inverse(entrance), exit);
		//transforms main cameras pos
		const glm::vec3 position = glm::vec3(linkedTransform *glm::vec4(myCamera.getPos(), 1.0f));
		//transforms main cameras forward direction --->
		const glm::vec3 forward = glm::vec3(linkedTransform * glm::vec4(myCamera.getForward(), 0.0f));
		//transforms main cameras up the way direction ^^^^
		const glm::vec3 up = glm::vec3(linkedTransform * glm::vec4(myCamera.getUp(), 0.0f));
		//applies transformed camera setpose
		portals[i].camera.setPose(position, forward, up);
		//matches the nearclippingplane with the EXIT portal
		portals[i].camera.setProjection(calculateObliqueProjection(portals[i].camera, exit));
	}
}

glm::mat4 MainGame::calculateObliqueProjection(const Camera& camera, const glm::mat4& exitTransform) const
{
	glm::mat4 projection = camera.getProjection();

	//gets the EXIT portals world pos
	const glm::vec3 planePosition = glm::vec3(exitTransform[3]);

	//gets the EXIT portals plane normal
	glm::vec3 planeNormal = glm::normalize(glm::vec3(exitTransform[2]));

	//make sure the normal point is away from the camera
	if (glm::dot(planeNormal, camera.getPos() - planePosition) > 0.0f)
	{
		planeNormal = -planeNormal;
	}

	const float clipOffset = PORTAL_CLIP_OFFSET;
	const glm::vec3 clippedPosition = planePosition + planeNormal * clipOffset;
	//builds clipping plane in the world space
	const glm::vec4 worldPlane(planeNormal, -glm::dot(planeNormal, clippedPosition));

	//transforms clipping plane into the cameras space
	const glm::vec4 cameraPlane = glm::transpose(glm::inverse(camera.getView())) * worldPlane;

	//takes away unstable projection when theyre too near to the plane
	if (cameraPlane.w >= -0.001f)
	{
		return projection;
	}

	const glm::vec4 q = glm::inverse(projection) * glm::vec4(
																	cameraPlane.x >= 0.0f ? 1.0f : -1.0f,
																	cameraPlane.y >= 0.0f ? 1.0f : -1.0f,
																	1.0f,
																	1.0f
															);
	const float denominator = glm::dot(cameraPlane, q);
	//takes away INVALID projection calcs
	if (denominator <= 0.0001f)
	{
		return projection;
	}

	const glm::vec4 c = cameraPlane * (2.0f / denominator);

	//replaces projections near the clipping plane
	projection[0][2] = c.x - projection[0][3];
	projection[1][2] = c.y - projection[1][3];
	projection[2][2] = c.z - projection[2][3];
	projection[3][2] = c.w - projection[3][3];
	return projection;//return
}

//finds camera movement through portal link
void MainGame::checkPortalTeleportation(const glm::vec3& previousPosition)
{
	const glm::vec3 currentPosition = myCamera.getPos();
	const float portalHalfWidth = PORTAL_WIDTH * 0.5f;
	const float portalHalfHeight = PORTAL_HEIGHT * 0.5f;
	const float exitOffset = PORTAL_EXIT_OFFSET;
	
	for (int i = 0; i < PORTAL_COUNT; i++)
	{
		const int linkedIndex = (i + 1) % PORTAL_COUNT;
		if (!portals[i].framebufferReady || !portals[linkedIndex].framebufferReady)
		{
			continue;
		}

		const glm::mat4 entrance = portals[i].portal.getRigidTransform();
		const glm::mat4 exit = portals[linkedIndex].portal.getRigidTransform();
		const glm::mat4 inverseEntrance = glm::inverse(entrance);
		//changes camera pos into local space
		const glm::vec3 previousLocal = glm::vec3(inverseEntrance * glm::vec4(previousPosition, 1.0f));
		const glm::vec3 currentLocal = glm::vec3(inverseEntrance * glm::vec4(currentPosition, 1.0f));
		//checks whether cameras crossed my portal plane
		const bool crossedPlane = (previousLocal.z > 0.0f && currentLocal.z <= 0.0f) || (previousLocal.z < 0.0f && currentLocal.z >= 0.0f);
		if (!crossedPlane)
		{
			continue;
		}

		//calc intersection with my plane
		const float t = previousLocal.z / (previousLocal.z - currentLocal.z);
		const glm::vec3 intersection = glm::mix(previousLocal, currentLocal, t);
		//checks whether intersection is inside
		const float x = intersection.x / portalHalfWidth;
		const float y = intersection.y / portalHalfHeight;


		if (x * x + y * y > 1.0f)
		{
			continue;
		}

		const glm::mat4 linkedTransform = calculateLinkedTransform(inverseEntrance, exit);
		glm::vec3 newPosition = glm::vec3(linkedTransform * glm::vec4(currentPosition, 1.0f));
		const glm::vec3 newForward = glm::vec3(linkedTransform * glm::vec4(myCamera.getForward(), 0.0f));
		const glm::vec3 newUp = glm::vec3(linkedTransform * glm::vec4(myCamera.getUp(), 0.0f));
		//offsets camera away from EXIT plane
		const glm::vec3 exitNormal = glm::normalize(glm::vec3(exit[2]));
		const float exitSide = previousLocal.z > 0.0f ? 1.0f : -1.0f;
		newPosition += exitNormal * exitSide * exitOffset;
		//applies teleported camera pose
		myCamera.setPose(newPosition, newForward, newUp);
		//stops multiple teleports in exact same frame
		return;
	}
}

#pragma endregion

#pragma region manages gride + mode

//setMode moves the pos on the gpu so that a mode change begins the grid over again
void MainGame::setMode(DrawMode newMode)
{
	if (mode == newMode)
		return;
	mode = newMode;
	layoutGrid();
}

int MainGame::gridSide() const
{
	return gridsSize;
}

void MainGame::layoutGrid()
{
	positions.resize(objectCount);
	velocities.resize(objectCount);
	transforms.resize(objectCount);
	initialiseObjectProperties();
	//const int side = gridSide();
	gridsSize = (static_cast<int>(ceilf(sqrtf(static_cast<float>(objectCount)))));
	const int side = gridsSize;
	unsigned int randomState = RANDOM_SEED;
	for (int i = 0; i < objectCount; i++)
	{
		if (benchmark)
		{
			int x = i % side - side / 2;
			int z = i / side - side / 2;
			float y = nextRandom01(randomState) * BOX_HEIGHT;
			positions[i] = glm::vec4(x * GRID_SPACING, y, z * GRID_SPACING, 0.0f);
		}
		else 
		{
			const float angle = nextRandom01(randomState) * 6.283185f;
			const float radius = glm::mix(BELT_INNER_RADIUS, BELT_OUTER_RADIUS, nextRandom01(randomState));
			float x = radius * std::cos(angle);
			float z = radius * std::sin(angle);
			float y = 5.0f + nextRandom01(randomState) * BELT_HEIGHT;
			positions[i] = glm::vec4(x, y, z, 0.0f);
		}
		float vx = nextVelocityComponent(randomState);
		float vy = nextVelocityComponent(randomState);
		float vz = nextVelocityComponent(randomState);
		velocities[i] = glm::vec4(vx, vy, vz, 0.0f);
	}
	glNamedBufferSubData(positionSSBO, 0, objectCount * sizeof(glm::vec4), positions.data());
	glNamedBufferSubData(velocitySSBO, 0, objectCount * sizeof(glm::vec4), velocities.data());
	resetTimingStatistics();
}

#pragma endregion

#pragma region GPU BUFFER MANAGEMENT

void MainGame::initGpuBuffers()
{
	//reference week 7 (camera UBO + subdata every frame)
	glCreateBuffers(1, &cameraUBO);
	glNamedBufferStorage(cameraUBO, sizeof(CameraData), nullptr, GL_DYNAMIC_STORAGE_BIT);
	glBindBufferBase(GL_UNIFORM_BUFFER, CAMERA_BINDING, cameraUBO);
	//reference week 8 (1 matrix per object, mode 1 fills it with sub data + mode 2 with compute)
	glCreateBuffers(1, &modelSSBO);
	glNamedBufferStorage(modelSSBO, MAX_OBJECT_COUNT * sizeof(glm::mat4), nullptr, GL_DYNAMIC_STORAGE_BIT);
	glCreateBuffers(1, &positionSSBO);
	glNamedBufferStorage(positionSSBO, MAX_OBJECT_COUNT * sizeof(glm::vec4), nullptr, GL_DYNAMIC_STORAGE_BIT);
	glCreateBuffers(1, &velocitySSBO);
	glNamedBufferStorage(velocitySSBO, MAX_OBJECT_COUNT * sizeof(glm::vec4), nullptr, GL_DYNAMIC_STORAGE_BIT);
	//2 timer pairs ---> compute then draw each reads a frame latee
	glCreateQueries(GL_TIME_ELAPSED, 2, computeTimer);
	glCreateQueries(GL_TIME_ELAPSED, 2, drawTimer);
}

void MainGame::updateCameraBuffer(const Camera& camera)
{
	CameraData cd;
	cd.view = camera.getView();
	cd.projection = camera.getProjection();
	cd.position = camera.getPos();
	cd.pad = 0.0f;
	glNamedBufferSubData(cameraUBO, 0, sizeof(cd), &cd);
}

#pragma endregion

#pragma region procedural objects helperss

//matches move.comp
static float proceduralHash(uint32_t seed)
{
	seed ^= seed >> 16u;
	seed *= 0x7feb352du;
	seed ^= seed >> 15u;
	seed *= 0x846ca68bu;
	seed ^= seed >> 16u;
	return static_cast<float>(seed >> 8u) / 16777215.0f;
}

//smoothNoise matching the compute shader
static float smoothNoise(float value, uint32_t seed)
{
	const float base = std::floor(value);
	const uint32_t cell = static_cast<uint32_t>(base);
	const float fraction = value - base;
	const float a = proceduralHash(cell + seed);
	const float b = proceduralHash(cell + seed + 1u);
	const float weight = fraction * fraction * (3.0f - 2.0f * fraction);
	return glm::mix(a, b, weight);
}

//matches move.comp
static void bounce(float& p, float& v, float lo, float hi)
{
	if (p > hi)
	{
		p = hi;
		v = -std::abs(v);
	}
	if (p < lo)
	{
		p = lo;
		v = std::abs(v);
	}
}

#pragma endregion

#pragma region procedural objecst properties

void MainGame::initialiseObjectProperties()
{
	constexpr float TWO_PI = 6.283185f;
	objectProperties.resize(objectCount);

	for (int i = 0; i < objectCount; i++)
	{
		const uint32_t seed = static_cast<uint32_t>(i);

		ObjectProperties& properties = objectProperties[i];

		properties.scale = OBJECT_SCALE * glm::mix(0.5f, 1.8f, proceduralHash(seed));
		properties.rotationSpeed = glm::mix(0.2f, 1.5f, proceduralHash(seed + 1000u));
		properties.rotationOffset = proceduralHash(seed + 2000u) * TWO_PI;
		const float axisY = glm::mix(-1.0f, 1.0f, proceduralHash(seed + 3000u));
		const float axisAngle = proceduralHash(seed + 4000u) * TWO_PI;
		const float axisRadius = std::sqrt(glm::max(0.0f, 1.0f - axisY * axisY));

		properties.rotationAxis = glm::vec3(axisRadius * std::cos(axisAngle), axisY, axisRadius * std::sin(axisAngle));
	}
}

#pragma endregion

#pragma region CPU object updates

void MainGame::updateObjectMovement(int index, float noiseTime, float halfSide)
{
	const uint32_t seed = static_cast<uint32_t>(index);
	//gets current p + v
	glm::vec3 p(positions[index]);
	glm::vec3 v(velocities[index]);
	//generates smoothNoise
	glm::vec3 noiseDirection(smoothNoise(noiseTime, seed * 3u + 5000u), smoothNoise(noiseTime, seed * 3u + 6000u), smoothNoise(noiseTime, seed * 3u + 7000u));
	noiseDirection = noiseDirection * 2.0f - 1.0f;
	//update p using the procedural movement
	p += (v + noiseDirection * NOISE_STRENGTH) * deltaSeconds;
	//handles bounce boundaries
	if (benchmark)
	{
		bounce(p.x, v.x, -halfSide, halfSide);
		bounce(p.y, v.y, 0.0f, BOX_HEIGHT);
		bounce(p.z, v.z, -halfSide, halfSide);
	}
	else
	{
		glm::vec2 horizontalPosition(p.x, p.z);
		float radius = glm::length(horizontalPosition);
		bounce(p.y, v.y, 5.0f, 5.0f + BELT_HEIGHT);
		if (radius < BELT_INNER_RADIUS || radius > BELT_OUTER_RADIUS)
		{
			glm::vec2 direction = radius > 0.0001f ? horizontalPosition / radius : glm::vec2(1.0f, 0.0f);
			const float correctedRadius = glm::clamp(radius, BELT_INNER_RADIUS, BELT_OUTER_RADIUS);
			p.x = direction.x * correctedRadius;
			p.z = direction.y * correctedRadius;
			glm::vec2 horizontalVelocity(v.x, v.z);
			const float radialVelocity = glm::dot(horizontalVelocity, direction);

			if ((radius < BELT_INNER_RADIUS && radialVelocity < 0.0f) || (radius > BELT_OUTER_RADIUS && radialVelocity > 0.0f))
			{
				horizontalVelocity = glm::reflect(horizontalVelocity, direction);
				v.x = horizontalVelocity.x;
				v.z = horizontalVelocity.y;
			}
		}
	}
	//keeps the updated p + v
	positions[index] = glm::vec4(p, 0.0f);
	velocities[index] = glm::vec4(v, 0.0f);
}

void MainGame::updateObjectMatrix(int index)
{
	//gets cached proceduralproperties
	const ObjectProperties& properties = objectProperties[index];
	//calc current rot angle
	const float angle = counter * properties.rotationSpeed + properties.rotationOffset;
	//builds model matrix
	transforms[index] =
							glm::translate(glm::vec3(positions[index])) *
							glm::rotate(angle, properties.rotationAxis) *
							glm::scale(glm::vec3(properties.scale));
}

//lab 9 cpu update extended to simulate object movement
void MainGame::updateTransforms()
{
	const float noiseTime = counter * NOISE_FREQUENCY;
	const float halfSide = gridSide() * GRID_SPACING / 2.0f;

	for (int i = 0; i < objectCount; i++)
	{
		updateObjectMovement(i, noiseTime, halfSide);
		updateObjectMatrix(i);
	}
}

//lab9 matrix upload to the model ssbo
void MainGame::uploadTransforms()
{
	glNamedBufferSubData(modelSSBO, 0, objectCount * sizeof(glm::mat4), transforms.data());
}

#pragma endregion

#pragma region GCU dispatchMove

//lab9 compute dispatcyh, ive extended it to support procedural asteroid belt movement
void MainGame::dispatchMove()
{
	glBindBufferBase(GL_SHADER_STORAGE_BUFFER, POSITION_BINDING, positionSSBO);   // read and written
	glBindBufferBase(GL_SHADER_STORAGE_BUFFER, VELOCITY_BINDING, velocitySSBO);   // read and written
	glBindBufferBase(GL_SHADER_STORAGE_BUFFER, MODEL_BINDING, modelSSBO);         // written

	// the grid is side objects wide at GRID_SPACING each, centred on the origin
	const float halfSide = gridSide() * GRID_SPACING / 2.0f;

	moveShader.Bind();
	glUniform1f(moveTimeLoc, counter);
	glUniform1f(moveDtLoc, deltaSeconds);
	glUniform1ui(moveCountLoc, (GLuint)objectCount);
	glUniform1f(moveHalfSideLoc, halfSide);
	glUniform1f(moveBoxHeightLoc, BOX_HEIGHT);

	//asteroid belt movement settings
	glUniform1i(moveBenchmarkLoc, benchmark ? 1 : 0);
	glUniform1f(moveBeltInnerRadiusLoc, BELT_INNER_RADIUS);
	glUniform1f(moveBeltOuterRadiusLoc, BELT_OUTER_RADIUS);
	glUniform1f(moveBeltHeightLoc, BELT_HEIGHT);

	// round up: 10,000 / 64 is 157 groups. The shader skips the spare threads.
	const GLuint groups = (GLuint)((objectCount + LOCAL_SIZE - 1) / LOCAL_SIZE);
	glDispatchCompute(groups, 1, 1);

	// the vertex shader reads what move.comp wrote
	glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT);
}
#pragma endregion

#pragma region object rendering 

//lab9 instanced rendering but extended with asteroid texturing
void MainGame::drawInstanced()
{
	glBindBufferBase(GL_SHADER_STORAGE_BUFFER, MODEL_BINDING, modelSSBO);
	instancedShader.Bind();
	asteroidTexture.Bind(0);
	instancedShader.setInt("asteroidTexture", 0);
	mesh1.drawInstanced(objectCount);
}

void MainGame::drawExplosion(const Camera& myCamera)
{
	//stores existing backface culling state
	const GLboolean cullingEnabled = glIsEnabled(GL_CULL_FACE);

	if (explosionBackfaceCulling)
	{
		glEnable(GL_CULL_FACE);
	}
	else
	{
		glDisable(GL_CULL_FACE);
	}

	explosionShader.Bind();
	explosionTexture.Bind(0);
	explosionShader.setInt("diffuse", 0);
	explosionShader.setFloat("time", counter);
	explosionShader.setFloat("magnitude", EXPLOSION_MAGNITUDE);
	explosionShader.setFloat("explosionSpeed", EXPLOSION_SPEED);
	glBindTextureUnit(3, explosionNoiseTexture);
	explosionShader.setInt("explosionNoiseTexture", 3);
	explosionShader.setBool("useExplosionNoise", useExplosionNoise && explosionNoiseTexture != 0);
	explosionShader.setFloat("explosionNoiseStrength", explosionNoiseStrength);
	//explosionShader.Update(explosionTransform, myCamera);
	explosionShader.setMat4("model", explosionTransform.GetModel());
	explosionShader.setMat4("viewProjection", myCamera.getViewProjection());
	explosionMesh.draw();

	//restores teh original rendering state
	if (cullingEnabled)
	{
		glEnable(GL_CULL_FACE);
	}
	else
	{
		glDisable(GL_CULL_FACE);
	}
}

void MainGame::drawReflection(const Camera& myCamera)
{
	reflectionShader.Bind();
	reflectionTexture.Bind(0);
	reflectionShader.setInt("surfaceTexture", 0);
	reflectionShader.setFloat("reflectionStrength", REFLECTION_STRENGTH);
	glActiveTexture(GL_TEXTURE2);
	glBindTexture(GL_TEXTURE_CUBE_MAP, skybox.textureID);
	reflectionShader.setInt("skybox", 2);
	reflectionShader.setVec3("cameraPos", myCamera.getPos());
	reflectionShader.setMat4("model", reflectionTransform.GetModel());
	reflectionShader.Update(reflectionTransform, myCamera);
	reflectionMesh.draw();
}

void MainGame::drawSpaceship(const Camera& myCamera)
{
	reflectionShader.Bind();
	spaceshipTexture.Bind(0);
	reflectionShader.setInt("surfaceTexture", 0);
	reflectionShader.setFloat("reflectionStrength", 0.15f);
	glActiveTexture(GL_TEXTURE2);
	glBindTexture(GL_TEXTURE_CUBE_MAP, skybox.textureID);
	reflectionShader.setInt("skybox", 2);
	reflectionShader.setVec3("cameraPos", myCamera.getPos());
	reflectionShader.setMat4("model", spaceshipTransform.GetModel());
	reflectionShader.Update(spaceshipTransform, myCamera);
	spaceshipMesh.draw();
}

void MainGame::renderScene(Camera& myCamera, bool renderPortals)
{
	//updates camera uniform buffer for the view point
	updateCameraBuffer(myCamera);
	//renders skybox
	glActiveTexture(GL_TEXTURE2);
	glBindTexture(GL_TEXTURE_CUBE_MAP, skybox.textureID);
	skybox.draw(&myCamera);

	//renders instanced objects
	if (showInstances || benchmark)
	{
		drawInstanced();
	}

	if (!benchmark)
	{
		if (showExplosion)
		{
			drawExplosion(myCamera);
		}

		if (showReflection)
		{
			drawReflection(myCamera);
		}

		drawSpaceship(myCamera);

		if (showPortal && renderPortals)
		{
			drawPortals(myCamera);
		}
	}
}

#pragma endregion

#pragma region portal rendering 

//draws all successful initialised portals (hopefully 2)
void MainGame::drawPortals(const Camera& myCamera)
{
	for (PortalData& data : portals)
	{
		if (!data.framebufferReady)
		{
			continue;
		}
		data.portal.draw(
							myCamera,
							counter,
							data.framebuffer.getColourTexture(),
							_gameDisplay.getWidth(),
							_gameDisplay.getHeight()
						);
	}
}

//renders both linked portals viewpoint
void MainGame::renderPortalViews()
{
	if (benchmark || !showPortal)
	{
		return;
	}
	//update camera pos + orientations
	updatePortalCameras();

	for (PortalData& data : portals)
	{
		if (!data.framebufferReady)
		{
			continue;
		}

		data.framebuffer.bind();
		//clearing colours + depth buffers
		glClearColor(0.8f, 0.8f, 0.8f, 1.0f);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
		//exclude portals to stop texture feedback
		renderScene(data.camera, false);
	}
	//returns rendering to main display
	Framebuffer::unbind();
	//restore the main display viewport
	glViewport(0, 0, _gameDisplay.getWidth(), _gameDisplay.getHeight());
}

#pragma endregion

#pragma region performanve benchmarking (timers :) )

//begin GPU timing using alternating query objects
void MainGame::beginTimer(const GLuint* queries)
{
	glBeginQuery(GL_TIME_ELAPSED, queries[frameIndex & 1]);
}

//end the active GPU timing query
void MainGame::endTimer()
{
	glEndQuery(GL_TIME_ELAPSED);
}

//read the previous frame's GPU timing result to reduce CPU stalls
double MainGame::readTimer(const GLuint* queries)
{
	if (frameIndex == 0)
		return 0.0;
	GLuint64 ns = 0;
	glGetQueryObjectui64v(queries[(frameIndex + 1) & 1], GL_QUERY_RESULT, &ns);
	return ns / 1.0e6;
}

//calculate elapsed CPU time in milliseconds
static double msSince(Uint64 then)
{
	return (SDL_GetPerformanceCounter() - then) * 1000.0 / SDL_GetPerformanceFrequency();
}

//reset accumulated timing statistics and sample counts
void MainGame::resetTimingStatistics()
{
	updateMsTotal = 0.0;
	submitMsTotal = 0.0;
	computeMsTotal = 0.0;
	drawMsTotal = 0.0;
	frameMsTotal = 0.0;
	framesTimed = 0;
	gpuSamples = 0;
	frameSamples = 0;
}

//original lab 9 performance reporting extended with valid sample counting
void MainGame::recordFrameTime()
{
	Uint64 now = SDL_GetPerformanceCounter();
	if (frameStart != 0)
	{
		double frameMs = (now - frameStart) * 1000.0 / SDL_GetPerformanceFrequency();
		deltaSeconds = (float)(frameMs / 1000.0);   // dt for move.comp next frame
		counter += deltaSeconds;
		frameMsTotal += frameMs;
		//count only frames with valid timing measurements
		frameSamples++;
	}
	frameStart = now;
	//print average performance statistics at regular frame intervals
	framesTimed++;
	if (framesTimed == FRAMES_PER_TIMING_PRINT)
	{
		static const char* names[] = { "", "cpu update", "compute move" };
		std::cout << names[(int)mode] << "  " << objectCount << " objects"
		          << "  update " << updateMsTotal / framesTimed << " ms"
		          << "  submit " << submitMsTotal / framesTimed << " ms"
		          << "  compute " << computeMsTotal / gpuSamples << " ms"
		          << "  draw " << drawMsTotal / gpuSamples << " ms"
		          << "  frame " << frameMsTotal / frameSamples << " ms" << std::endl;
		resetTimingStatistics();

		// --bench: the first print of a mode includes the switch, keep the second, then move on
		if (benchmark && ++printsThisMode == 2)
		{
			printsThisMode = 0;
			if (mode == DrawMode::COMPUTE_MOVE)
				_gameState = GameState::EXIT;
			else
				setMode((DrawMode)((int)mode + 1));
		}
	}
}

#pragma endregion

#pragma region orbital movementt

void MainGame::updateOrbitalSpaceship()
{
	const float orbitAngle = counter * SPACESHIP_ORBIT_SPEED;
	const float posX = std::sin(orbitAngle) * SPACESHIP_ORBIT_RADIUS;
	const float posY = SPACESHIP_ORBIT_HEIGHT;
	const float posZ = std::cos(orbitAngle) * SPACESHIP_ORBIT_RADIUS;
	const float rotY = counter * SPACESHIP_ROTATION_SPEED;
	spaceshipTransform.SetPos(glm::vec3(posX, posY, posZ));
	spaceshipTransform.SetRot(glm::vec3(0.0f, rotY, 0.0f));
}

#pragma endregion

#pragma region game l00p 

void MainGame::gameLoop()
{
	while (_gameState != GameState::EXIT)
	{
		processInput();
		//new
		updateCameraMovement();
		if (!benchmark)
			updateOrbitalSpaceship();
		drawGame();
	}
}

#pragma endregion

#pragma region process input

//original labs input handling, extended with ui + rendering texhnique controls
void MainGame::processInput()
{
	SDL_Event evnt;
	while (SDL_PollEvent(&evnt))
	{
		switch (evnt.type)
		{
		case SDL_QUIT:
			_gameState = GameState::EXIT;
			break;
		//handles ui + mouse
		case SDL_MOUSEBUTTONDOWN:
			if (!benchmark && evnt.button.button == SDL_BUTTON_LEFT)
			{
				if (showUI)
				{
					const int mouseX = evnt.button.x;
					const int mouseY = evnt.button.y;
					//this checks whether the mouse is within checbox
					if (mouseX >= 40 && mouseX < 70)
					{
						//explosion checkbox
						if (mouseY >= 45 && mouseY < 75)
						{
							showExplosion = !showExplosion;
						}
						//reflection checkbox
						else if (mouseY >= 105 && mouseY < 135)
						{
							showReflection = !showReflection;
						}
						//instances checkbox
						else if (mouseY >= 165 && mouseY < 195)
						{
							showInstances = !showInstances;
						}
						//portal checkbox
						else if (mouseY >= 225 && mouseY < 255)
						{
							showPortal = !showPortal;
						}
					}
				}
				else
				{
					SDL_SetRelativeMouseMode(SDL_TRUE);
				}
			}
			break;
		//disables mouse during benchmarking OR ui 
		case SDL_MOUSEMOTION:
			if (!benchmark && !showUI && SDL_GetRelativeMouseMode()) 
			{
				myCamera.RotateY(-evnt.motion.xrel * MOUSE_SENSITIVITY);
				myCamera.Pitch(-evnt.motion.yrel * MOUSE_SENSITIVITY);
			}
			break;
		case SDL_KEYDOWN:
			if (evnt.key.repeat)   //held key must not fire again nono
				break;
			//toggles ui + release OR captures the mosue
			if (!benchmark && evnt.key.keysym.sym == SDLK_TAB) 
			{
				showUI = !showUI;
				SDL_SetRelativeMouseMode(showUI ? SDL_FALSE : SDL_TRUE);
			}
			//resets camera to its initial viewpoint
			if (!benchmark && evnt.key.keysym.sym == SDLK_r) 
			{
				placeCamera();
			}
			//toggle explosion backface culling
			if (!benchmark && evnt.key.keysym.sym == SDLK_b)
			{
				explosionBackfaceCulling = !explosionBackfaceCulling;

				std::cout << "explosion backface culling ->" << (explosionBackfaceCulling ? "ON" : "OFF") << std::endl;
			}
			//toggle compute-generated explosion noise
			if (!benchmark && evnt.key.keysym.sym == SDLK_n)
			{
				useExplosionNoise = !useExplosionNoise;

				std::cout << "explosion noise ---->" << (useExplosionNoise ? "ON" : "OFF") << std::endl;
			}
			//rreleases mouse
			if (evnt.key.keysym.sym == SDLK_ESCAPE) 
			{
				SDL_SetRelativeMouseMode(SDL_FALSE);
			}
			//switch to cpu and gcu game objects (asteroids)
			if (evnt.key.keysym.sym >= SDLK_1 && evnt.key.keysym.sym <= SDLK_2)
				setMode((DrawMode)(evnt.key.keysym.sym - SDLK_1 + 1));
			//increase OR decrease benchmark object count
			if (evnt.key.keysym.sym == SDLK_UP || evnt.key.keysym.sym == SDLK_DOWN)
			{
				const bool up = (evnt.key.keysym.sym == SDLK_UP);
				if (up && objectCount * 10 > MAX_OBJECT_COUNT)
					std::cout << "already at the ceiling: " << MAX_OBJECT_COUNT << " objects" << std::endl;
				else if (!up && objectCount / 10 < MIN_OBJECT_COUNT)
					std::cout << "already at the floor: " << MIN_OBJECT_COUNT << " objects" << std::endl;
				else
				{
					objectCount = up ? objectCount * 10 : objectCount / 10;
					std::cout << "object count " << objectCount << std::endl;
					layoutGrid();
					placeCamera();
				}
			}
			break;
		}
	}
}

#pragma endregion

#pragma region update camear movement 

void MainGame::updateCameraMovement()
{
	if (benchmark || showUI)
		return;

	const Uint8* keys = SDL_GetKeyboardState(nullptr);
	//const float cameraSpeed = 70.0f;
	const float cameraSpeed = keys[SDL_SCANCODE_LSHIFT] ? CAMERA_SPRINT_SPEED : CAMERA_MOVE_SPEED;
	const float movement = cameraSpeed * deltaSeconds;
	bool cameraMoved = false;

	//store camera pos before camera
	const glm::vec3 previousPosition = myCamera.getPos();

	if (keys[SDL_SCANCODE_W]) 
	{
		myCamera.MoveForward(movement);
		cameraMoved = true;
	}
	if (keys[SDL_SCANCODE_S])
	{
		myCamera.MoveForward(-movement);
		cameraMoved = true;
	}
	if (keys[SDL_SCANCODE_A])
	{
		myCamera.MoveRight(movement);
		cameraMoved = true;
	}
	if (keys[SDL_SCANCODE_D])
	{
		myCamera.MoveRight(-movement);
		cameraMoved = true;
	}
	if (keys[SDL_SCANCODE_Q])
	{
		myCamera.MoveVertical(-movement);
		cameraMoved = true;
	}
	if (keys[SDL_SCANCODE_E])
	{
		myCamera.MoveVertical(movement);
		cameraMoved = true;
	}
	if (cameraMoved)
	{
		if (showPortal)
		{
			checkPortalTeleportation(previousPosition);
		}
	}
}

#pragma endregion

#pragma region drawGame

void MainGame::drawGame()
{
	_gameDisplay.clearDisplay(0.8f, 0.8f, 0.8f, 1.0f);
	Uint64 t0 = SDL_GetPerformanceCounter();
	//updateCameraBuffer(); does this work XD
	beginTimer(computeTimer);
	switch (mode)
	{
		case DrawMode::CPU_UPDATE:   updateTransforms();
			break;
		case DrawMode::COMPUTE_MOVE: dispatchMove();      
			break;
	}
	endTimer();
	updateMsTotal += msSince(t0);
	beginTimer(drawTimer);
	Uint64 t1 = SDL_GetPerformanceCounter();

	//upload cpu transforms once a frame
	if (mode == DrawMode::CPU_UPDATE)
	{
		uploadTransforms();
	}

	//renders linked portal views
	renderPortalViews();

	//renders main scene
	renderScene(myCamera, true);
	submitMsTotal += msSince(t1);
	endTimer();

	//collects valid gpu timing samples
	if (frameIndex > 0)
	{
		computeMsTotal += readTimer(computeTimer);
		drawMsTotal += readTimer(drawTimer);
		gpuSamples++;
	}

	if (showUI && !benchmark) 
	{
		//std::cout << "this should be drawing UI" << std::endl;
		uiRenderer.begin();
		uiRenderer.drawRectangle(20.0f, 20.0f, 280.0f, 280.0f, glm::vec4(0.05f, 0.08f, 0.12f, 0.85f));
		const glm::vec4 enabledColour(0.2f, 0.8f, 0.3f, 1.0f);
		const glm::vec4 disabledColour(0.8f, 0.2f, 0.2f, 1.0f);
		const glm::vec4 explosionColour = showExplosion ? enabledColour : disabledColour;
		const glm::vec4 reflectionColour = showReflection ? enabledColour : disabledColour;
		const glm::vec4 instancesColour = showInstances ? enabledColour : disabledColour;
		const glm::vec4 portalColour = showPortal ? enabledColour : disabledColour;
		//my checkboxes
		uiRenderer.drawRectangle(40.0f, 45.0f, 30.0f, 30.0f, explosionColour);
		uiRenderer.drawRectangle(40.0f, 105.0f, 30.0f, 30.0f, reflectionColour);
		uiRenderer.drawRectangle(40.0f, 165.0f, 30.0f, 30.0f, instancesColour);
		uiRenderer.drawRectangle(40.0f, 225.0f, 30.0f, 30.0f, portalColour);
		uiRenderer.end();
	}
	_gameDisplay.swapBuffer();
	frameIndex++;
	recordFrameTime();
}

#pragma endregion

