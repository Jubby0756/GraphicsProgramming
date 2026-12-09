#include "MainGame.h"
#include "Camera.h"
#include <iostream>
#include <cmath>

static const int START_OBJECT_COUNT = 10000;
static const int MIN_OBJECT_COUNT = 100;
static const int MAX_OBJECT_COUNT = 1000000;   // immutable storage cannot grow, so allocate the ceiling
static const float GRID_SPACING = 2.0f;
static const float OBJECT_SCALE = 0.6f;        // same 0.6 in move.comp
static const int FRAMES_PER_TIMING_PRINT = 60;

static const GLuint CAMERA_BINDING = 0;
static const GLuint MODEL_BINDING = 2;
static const GLuint POSITION_BINDING = 3;      // "binding = 3" in move.comp
static const GLuint VELOCITY_BINDING = 4;      // "binding = 4" in move.comp

static const int LOCAL_SIZE = 64;              // invocations per workgroup, local_size_x in move.comp

// the box the objects bounce in: x and z within +-halfSide, y from 0 to BOX_HEIGHT
static const float BOX_HEIGHT = 40.0f;
static const float MIN_SPEED = 2.0f;
static const float MAX_SPEED = 6.0f;

// small LCG so every run starts the same
static const unsigned int RANDOM_SEED = 12345u;
static const unsigned int LCG_MULTIPLIER = 1664525u;
static const unsigned int LCG_INCREMENT = 1013904223u;

// camera backs off with the grid. 200 units gives the Week 8 position (0, 70, -150)
static const float MIN_CAMERA_EXTENT = 200.0f;
static const float CAMERA_HEIGHT_PER_EXTENT = 0.35f;
static const float CAMERA_BACK_PER_EXTENT = 0.75f;
static const float CAMERA_FOV = 70.0f;
static const float CAMERA_FAR = 5000.0f;
static const float MOUSE_SENSITIVITY = 0.002f;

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

MainGame::MainGame()
{
	_gameState = GameState::PLAY;
	benchmark = false;
	printsThisMode = 0;
	mode = DrawMode::CPU_UPDATE;
	objectCount = START_OBJECT_COUNT;
	gridsSize = 0; //newneww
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
}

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

	if (!benchmark)
		SDL_SetRelativeMouseMode(SDL_TRUE);

	mesh1.loadModel("..\\res\\ball.obj");
	instancedShader.init("..\\res\\instanced.vert", "..\\res\\object.frag");

	//EXPLOSION TIME
	explosionMesh.loadModel("..\\res\\monkey3.obj");
	explosionShader.initGeo(
		"../res/shaderGeoText.vert",
		"../res/shaderGeoText.geom",
		"../res/shaderGeoText.frag"
	);
	explosionTexture.init("..\\res\\bricks.jpg");


	reflectionShader.init(
		"../res/shaderReflection.vert",
		"../res/shaderReflection.frag"
		);

	reflectionTexture.init("../res/bricks.jpg");


	//new
	glm::vec3 explosionPosition(-20.0f, 15.0f, 0.0f);
	glm::vec3 explosionScale(8.5f, 8.5f, 8.5f);
	explosionTransform.SetPos(explosionPosition);
	explosionTransform.SetScale(explosionScale);

	glm::vec3 reflectionPosition(20.0f, 15.0f, 0.0f);
	glm::vec3 reflectionScale(8.5f, 8.5f, 8.5f);
	reflectionTransform.SetPos(reflectionPosition);
	reflectionTransform.SetScale(reflectionScale);

	moveShader.initCompute("..\\res\\move.comp");
	moveTimeLoc = glGetUniformLocation(moveShader.getID(), "time");
	moveDtLoc = glGetUniformLocation(moveShader.getID(), "dt");
	moveCountLoc = glGetUniformLocation(moveShader.getID(), "objectCount");
	moveHalfSideLoc = glGetUniformLocation(moveShader.getID(), "halfSide");
	moveBoxHeightLoc = glGetUniformLocation(moveShader.getID(), "boxHeight");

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

#ifdef _DEBUG
	std::cout << "DEBUG build: the CPU matrix loop is ~100x slower than Release. Measure in Release." << std::endl;
#else
	std::cout << "Release build" << std::endl;
#endif
	std::cout << "keys: 1 cpu update  2 compute move\n"
	          << "      up / down: object count x10 / /10, from " << MIN_OBJECT_COUNT << " to " << MAX_OBJECT_COUNT
	          << " (starting at " << objectCount << ")" << std::endl;
}

// the grid's width in world units, never less than MIN_CAMERA_EXTENT
float MainGame::gridExtent()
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
		CAMERA_FOV, (float)_gameDisplay.getWidth() / _gameDisplay.getHeight(), 0.1f, CAMERA_FAR);
	myCamera.setLook(glm::vec3(0.0f, 0.0f, 0.0f));
	updateCameraBuffer(); //instead of darw calling updateCamerBuffer all da time so did this so it can upload thhe camera data when it changes instead
}

// mode 2 moves the positions on the GPU, so a mode change starts the grid again
void MainGame::setMode(DrawMode newMode)
{
	
	if (mode == newMode)
		return;
	mode = newMode;
	layoutGrid();
}

int MainGame::gridSide()
{
	//return (int)ceilf(sqrtf((float)objectCount));
	return gridsSize;
}

// Square grid on the XZ plane, centred on the origin. 10,000 objects is 100 x 100.
// The only upload of positions and velocities. After this the compute shader owns them.
void MainGame::layoutGrid()
{
	positions.resize(objectCount);
	velocities.resize(objectCount);
	transforms.resize(objectCount);

	// mode 2 starts at random heights so the balls are not all on the floor
	const bool scatterHeight = (mode != DrawMode::CPU_UPDATE);
	//const int side = gridSide();
	gridsSize = (static_cast<int>(ceilf(sqrtf(static_cast<float>(objectCount)))));
	const int side = gridsSize;

	unsigned int randomState = RANDOM_SEED;
	for (int i = 0; i < objectCount; i++)
	{
		int x = i % side - side / 2;
		int z = i / side - side / 2;
		float y = 0.0f;
		if (scatterHeight)
			y = nextRandom01(randomState) * BOX_HEIGHT;
		positions[i] = glm::vec4(x * GRID_SPACING, y, z * GRID_SPACING, 0.0f);

		float vx = nextVelocityComponent(randomState);
		float vy = nextVelocityComponent(randomState);
		float vz = nextVelocityComponent(randomState);
		velocities[i] = glm::vec4(vx, vy, vz, 0.0f);
	}

	glNamedBufferSubData(positionSSBO, 0, objectCount * sizeof(glm::vec4), positions.data());
	glNamedBufferSubData(velocitySSBO, 0, objectCount * sizeof(glm::vec4), velocities.data());
}

void MainGame::initGpuBuffers()
{
	// Week 7: camera UBO, SubData every frame
	glCreateBuffers(1, &cameraUBO);
	glNamedBufferStorage(cameraUBO, sizeof(CameraData), nullptr, GL_DYNAMIC_STORAGE_BIT);
	glBindBufferBase(GL_UNIFORM_BUFFER, CAMERA_BINDING, cameraUBO);

	// Week 8: one matrix per object. Mode 1 fills it with SubData, mode 2 with compute.
	glCreateBuffers(1, &modelSSBO);
	glNamedBufferStorage(modelSSBO, MAX_OBJECT_COUNT * sizeof(glm::mat4), nullptr, GL_DYNAMIC_STORAGE_BIT);

	glCreateBuffers(1, &positionSSBO);
	glNamedBufferStorage(positionSSBO, MAX_OBJECT_COUNT * sizeof(glm::vec4), nullptr, GL_DYNAMIC_STORAGE_BIT);
	glCreateBuffers(1, &velocitySSBO);
	glNamedBufferStorage(velocitySSBO, MAX_OBJECT_COUNT * sizeof(glm::vec4), nullptr, GL_DYNAMIC_STORAGE_BIT);

	// two timer pairs, compute then draw, each read a frame late
	glCreateQueries(GL_TIME_ELAPSED, 2, computeTimer);
	glCreateQueries(GL_TIME_ELAPSED, 2, drawTimer);
}

void MainGame::updateCameraBuffer()
{
	CameraData cd;
	cd.view = myCamera.getView();
	cd.projection = myCamera.getProjection();
	cd.position = myCamera.getPos();
	cd.pad = 0.0f;
	glNamedBufferSubData(cameraUBO, 0, sizeof(cd), &cd);
}

// mode 1: the Week 8 loop. This is the update column.
void MainGame::updateTransforms()
{
	const glm::vec3 up(0.0f, 1.0f, 0.0f);
	const glm::vec3 scale(OBJECT_SCALE);
	for (int i = 0; i < objectCount; i++)
		transforms[i] = glm::translate(glm::vec3(positions[i])) * glm::rotate(counter + i * 0.01f, up) * glm::scale(scale);
}

void MainGame::uploadTransforms()
{
	glNamedBufferSubData(modelSSBO, 0, objectCount * sizeof(glm::mat4), transforms.data());
}

// mode 2: move.comp owns positions and velocities and writes the matrices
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

	// round up: 10,000 / 64 is 157 groups. The shader skips the spare threads.
	const GLuint groups = (GLuint)((objectCount + LOCAL_SIZE - 1) / LOCAL_SIZE);
	glDispatchCompute(groups, 1, 1);

	// the vertex shader reads what move.comp wrote
	glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT);
}

void MainGame::drawInstanced()
{
	glBindBufferBase(GL_SHADER_STORAGE_BUFFER, MODEL_BINDING, modelSSBO);
	instancedShader.Bind();
	mesh1.drawInstanced(objectCount);
}

void MainGame::drawExplosion()
{
	explosionShader.Bind();
	explosionTexture.Bind(0);
	explosionShader.setInt("diffuse",0);
	explosionShader.setFloat("time",counter);
	explosionShader.setFloat("magnitude", 8.0f);
	explosionShader.setFloat("explosionSpeed", 1.0f);
	explosionShader.Update(explosionTransform, myCamera);
	explosionMesh.draw();
}

void MainGame::drawReflection() 
{
	reflectionShader.Bind();
	reflectionTexture.Bind(0);
	reflectionShader.setInt("surfaceTexture", 0);
	reflectionShader.setFloat("reflectionStrength", 0.5f);
	glActiveTexture(GL_TEXTURE2);
	glBindTexture(GL_TEXTURE_CUBE_MAP, skybox.textureID);
	reflectionShader.setInt("skybox", 2);
	reflectionShader.setVec3("cameraPos", myCamera.getPos());
	reflectionShader.setMat4("model", reflectionTransform.GetModel());
	reflectionShader.Update(reflectionTransform, myCamera);
	mesh1.draw();
}

void MainGame::beginTimer(GLuint* queries)
{
	glBeginQuery(GL_TIME_ELAPSED, queries[frameIndex & 1]);
}

void MainGame::endTimer()
{
	glEndQuery(GL_TIME_ELAPSED);
}

// last frame's query. This frame's has not run yet and asking for it would stall.
double MainGame::readTimer(GLuint* queries)
{
	if (frameIndex == 0)
		return 0.0;
	GLuint64 ns = 0;
	glGetQueryObjectui64v(queries[(frameIndex + 1) & 1], GL_QUERY_RESULT, &ns);
	return ns / 1.0e6;
}

static double msSince(Uint64 then)
{
	return (SDL_GetPerformanceCounter() - then) * 1000.0 / SDL_GetPerformanceFrequency();
}

void MainGame::recordFrameTime()
{
	Uint64 now = SDL_GetPerformanceCounter();
	if (frameStart != 0)
	{
		double frameMs = (now - frameStart) * 1000.0 / SDL_GetPerformanceFrequency();
		deltaSeconds = (float)(frameMs / 1000.0);   // dt for move.comp next frame
		counter += deltaSeconds;
		frameMsTotal += frameMs;
	}
	frameStart = now;

	framesTimed++;
	if (framesTimed == FRAMES_PER_TIMING_PRINT)
	{
		static const char* names[] = { "", "cpu update", "compute move" };
		std::cout << names[(int)mode] << "  " << objectCount << " objects"
		          << "  update " << updateMsTotal / framesTimed << " ms"
		          << "  submit " << submitMsTotal / framesTimed << " ms"
		          << "  compute " << computeMsTotal / framesTimed << " ms"
		          << "  draw " << drawMsTotal / framesTimed << " ms"
		          << "  frame " << frameMsTotal / framesTimed << " ms" << std::endl;
		updateMsTotal = submitMsTotal = computeMsTotal = drawMsTotal = frameMsTotal = 0.0;
		framesTimed = 0;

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

void MainGame::gameLoop()
{
	while (_gameState != GameState::EXIT)
	{
		processInput();
		//new
		updateCameraMovement();
		drawGame();
	}
}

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
		case SDL_MOUSEBUTTONDOWN:
			if (!benchmark && evnt.button.button == SDL_BUTTON_LEFT) 
			{
				SDL_SetRelativeMouseMode(SDL_TRUE);
			}
			break;
		case SDL_MOUSEMOTION:
			if (!benchmark && SDL_GetRelativeMouseMode()) 
			{
				myCamera.RotateY(-evnt.motion.xrel * MOUSE_SENSITIVITY);
				myCamera.Pitch(-evnt.motion.xrel * MOUSE_SENSITIVITY);
				updateCameraBuffer();

			}
			break;
		case SDL_KEYDOWN:
			if (evnt.key.repeat)   // a held key must not fire again
				break;
			if (!benchmark && evnt.key.keysym.sym == SDLK_r) 
			{
				placeCamera();
			}
			if (evnt.key.keysym.sym == SDLK_ESCAPE) 
			{
				SDL_SetRelativeMouseMode(SDL_FALSE);
			}
			if (evnt.key.keysym.sym >= SDLK_1 && evnt.key.keysym.sym <= SDLK_2)
				setMode((DrawMode)(evnt.key.keysym.sym - SDLK_1 + 1));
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

void MainGame::updateCameraMovement()
{
	if (benchmark)
		return;

	const Uint8* keys = SDL_GetKeyboardState(nullptr);
	//const float cameraSpeed = 70.0f;
	const float cameraSpeed = keys[SDL_SCANCODE_LSHIFT] ? 180.0f : 60.0f;
	const float movement = cameraSpeed * deltaSeconds;
	bool cameraMoved = false;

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
		updateCameraBuffer();
	}
}

void MainGame::drawGame()
{
	_gameDisplay.clearDisplay(0.8f, 0.8f, 0.8f, 1.0f);


	// update: CPU time making the per-object data. Mode 1 the loop, mode 2 the dispatch.
	Uint64 t0 = SDL_GetPerformanceCounter();
	//updateCameraBuffer(); does this work XD
	beginTimer(computeTimer);                  // nothing is dispatched in mode 1, so it reads ~0
	switch (mode)
	{
	case DrawMode::CPU_UPDATE:   updateTransforms();   break;
	case DrawMode::COMPUTE_MOVE: dispatchMove();       break;
	}
	endTimer();
	updateMsTotal += msSince(t0);

	beginTimer(drawTimer);
	glActiveTexture(GL_TEXTURE2);
	glBindTexture(GL_TEXTURE_CUBE_MAP, skybox.textureID);
	skybox.draw(&myCamera);

	// submit: CPU time to issue the draw, not to run it. Mode 1 also issues its upload here.
	Uint64 t1 = SDL_GetPerformanceCounter();
	if (mode == DrawMode::CPU_UPDATE)
		uploadTransforms();
	drawInstanced();
	if (!benchmark) 
	{
		drawExplosion();
		drawReflection();
	}

	submitMsTotal += msSince(t1);
	endTimer();

	computeMsTotal += readTimer(computeTimer);   // outside the CPU regions: a read can wait
	drawMsTotal += readTimer(drawTimer);

	_gameDisplay.swapBuffer();
	frameIndex++;
	recordFrameTime();
}
