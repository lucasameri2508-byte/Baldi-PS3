char version[] = "ALPHA 0.0.1";

#include "raylib.h"
#include "raymath.h"
#include "rlgl.h"
#include <math.h>
#include <time.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <malloc.h>

#include "soundlib/spu_soundlib.h"
#include "soundlib/audioplayer.h"
#include "spu_soundmodule.bin.h"
#include "temp_ogg_bin.h"
#include "intro_mp3_bin.h"

#include "baldi_intro_ogg_bin.h"

typedef enum GameScreen { TITLE = 0, GAME } GameScreen;

typedef struct
{
    short x;
    short y;
} BFSNode;

typedef struct
{
    short *pcm;
    int pcm_size;
    int freq;
    int stereo;
} SoundEffect;

SoundEffect baldi_intro;

int LoadSFX(SoundEffect *sfx, const void *data, int size)
{
    sfx->pcm_size = size * 20;
	sfx->pcm = memalign(32, sfx->pcm_size);

    if(!sfx->pcm) return 0;
    if(DecodeAudio((void *)data,size,sfx->pcm,&sfx->pcm_size,&sfx->freq,&sfx->stereo) != 0)
    {
        free(sfx->pcm);
        sfx->pcm = NULL;
        return 0;
    }

    return 1;
}

void init_sfx()
{
	LoadSFX(&baldi_intro, baldi_intro_ogg_bin, baldi_intro_ogg_bin_size);
}

void PlaySFX(SoundEffect *sfx)
{
	int voice = SND_GetFirstUnusedVoice();
    if (voice < 1) return;
	
    SND_SetVoice(voice, sfx->stereo ? VOICE_STEREO_16BIT : VOICE_MONO_16BIT,
        sfx->freq, 0, sfx->pcm, sfx->pcm_size, 255, 255, NULL);
}

#define MAX_MAP_W 256
#define MAX_MAP_H 256
#define MAX_QUEUE (MAX_MAP_W*MAX_MAP_H)

bool visited[MAX_MAP_H][MAX_MAP_W];

short parentX[MAX_MAP_H][MAX_MAP_W];
short parentY[MAX_MAP_H][MAX_MAP_W];

BFSNode queue[MAX_QUEUE];

bool CheckWallCollision(Vector2 pos, float radius, Color *mapPixels, int mapWidth, int mapHeight, Vector3 mapPosition)
{
    int cellX = (int)(pos.x - mapPosition.x);
    int cellY = (int)(pos.y - mapPosition.z);

    if (cellX < 0 || cellX >= mapWidth || cellY < 0 || cellY >= mapHeight) return true;

    for (int y = cellY - 1; y <= cellY + 1; y++)
    {
        for (int x = cellX - 1; x <= cellX + 1; x++)
        {
            if (x < 0 || x >= mapWidth || y < 0 || y >= mapHeight) continue;

            Color current = mapPixels[y * mapWidth + x];

            // IGNORE doors (blue pixels) so players can walk through them
            if (current.b == 255) continue;

            float left   = mapPosition.x + (float)x;
            float right  = left + 1.0f;
            float top    = mapPosition.z + (float)y;
            float bottom = top + 1.0f;

            // West Boundary Wall
            if (x > 0)
            {
                Color leftNeighbor = mapPixels[y * mapWidth + (x - 1)];
                if (leftNeighbor.b != 255)
                {
                    bool isOuter = (current.r == 0 && current.g == 0 && current.b == 0) || 
                                   (leftNeighbor.r == 0 && leftNeighbor.g == 0 && leftNeighbor.b == 0);
                                   
                    if (isOuter && (current.r != leftNeighbor.r || current.g != leftNeighbor.g || current.b != leftNeighbor.b))
                    {
                        if (CheckCollisionCircleRec(pos, radius, (Rectangle){ left - 0.02f, top, 0.04f, 1.0f }))
                            return true;
                    }
                }
            }

            // East Boundary Wall
            if (x < mapWidth - 1)
            {
                Color rightNeighbor = mapPixels[y * mapWidth + (x + 1)];
                if (rightNeighbor.b != 255)
                {
                    bool isOuter = (current.r == 0 && current.g == 0 && current.b == 0) || 
                                   (rightNeighbor.r == 0 && rightNeighbor.g == 0 && rightNeighbor.b == 0);

                    if (isOuter && (current.r != rightNeighbor.r || current.g != rightNeighbor.g || current.b != rightNeighbor.b))
                    {
                        if (CheckCollisionCircleRec(pos, radius, (Rectangle){ right - 0.02f, top, 0.04f, 1.0f }))
                            return true;
                    }
                }
            }

            // North Boundary Wall
            if (y > 0)
            {
                Color topNeighbor = mapPixels[(y - 1) * mapWidth + x];
                if (topNeighbor.b != 255)
                {
                    bool isOuter = (current.r == 0 && current.g == 0 && current.b == 0) || 
                                   (topNeighbor.r == 0 && topNeighbor.g == 0 && topNeighbor.b == 0);

                    if (isOuter && (current.r != topNeighbor.r || current.g != topNeighbor.g || current.b != topNeighbor.b))
                    {
                        if (CheckCollisionCircleRec(pos, radius, (Rectangle){ left, top - 0.02f, 1.0f, 0.04f }))
                            return true;
                    }
                }
            }

            // South Boundary Wall
            if (y < mapHeight - 1)
            {
                Color bottomNeighbor = mapPixels[(y + 1) * mapWidth + x];
                if (bottomNeighbor.b != 255)
                {
                    bool isOuter = (current.r == 0 && current.g == 0 && current.b == 0) || 
                                   (bottomNeighbor.r == 0 && bottomNeighbor.g == 0 && bottomNeighbor.b == 0);

                    if (isOuter && (current.r != bottomNeighbor.r || current.g != bottomNeighbor.g || current.b != bottomNeighbor.b))
                    {
                        if (CheckCollisionCircleRec(pos, radius, (Rectangle){ left, bottom - 0.02f, 1.0f, 0.04f }))
                            return true;
                    }
                }
            }
        }
    }

    return false;
}

bool FindPath(Color *mapPixels, int mapWidth, int mapHeight, int startX, int startY, int goalX, int goalY)
{
    memset(visited,0,sizeof(visited));

    int head = 0;
    int tail = 0;

    queue[tail++] = (BFSNode){startX,startY};

    visited[startY][startX] = true;
    parentX[startY][startX] = startX;
    parentY[startY][startX] = startY;

    const int dx[8] = { 1,-1,0,0, 1, 1,-1,-1 };
	const int dy[8] = { 0,0,1,-1, 1,-1, 1,-1 };

    while(head<tail)
    {
        BFSNode cur = queue[head++];

        if(cur.x==goalX && cur.y==goalY) return true;

        for(int i=0;i<8;i++)
        {
            int nx = cur.x + dx[i];
            int ny = cur.y + dy[i];

            if(nx<0 || ny<0 || nx>=mapWidth || ny>=mapHeight) continue;
			if (dx[i] != 0 && dy[i] != 0)
			{
				// both side tiles must be empty
				if (mapPixels[cur.y * mapWidth + nx].r == 255) continue;
				if (mapPixels[ny * mapWidth + cur.x].r == 255) continue;
			}
            if(visited[ny][nx]) continue;
            if(mapPixels[ny*mapWidth+nx].r==255) continue;
			
            visited[ny][nx]=true;
            parentX[ny][nx]=cur.x;
            parentY[ny][nx]=cur.y;

            queue[tail++] = (BFSNode){nx,ny};
        }
    }

    return false;
}

void GetNextTile(int startX, int startY, int goalX, int goalY, int *nextX, int *nextY)
{
    int x = goalX;
    int y = goalY;

    while (1)
    {
        int px = parentX[y][x];
        int py = parentY[y][x];

        if (px == startX && py == startY)
        {
            *nextX = x;
            *nextY = y;
            return;
        }

        if (px == x && py == y)
        {
            *nextX = startX;
            *nextY = startY;
            return;
        }

        x = px;
        y = py;
    }
}

void Initialize()
{
	u32 spu;
	sysSpuImage spu_image;
	sysSpuInitialize(6, 5);
	sysSpuRawCreate(&spu, NULL);
	sysSpuImageImport(&spu_image, spu_soundmodule_bin, 0);
	sysSpuRawImageLoad(spu, &spu_image);
	SND_Init(spu);
}

void Intro_Play()
{
	FILE *fp_title;
	fp_title = (FILE *)mem_open((char *)intro_mp3_bin, intro_mp3_bin_size);
	PlayAudiofd(fp_title, 0, AUDIO_ONE_TIME);
	PlaySFX(&baldi_intro);
}

#define MAX_CLASSROOMS 16

typedef enum
{
    DOOR_NORTH,
    DOOR_SOUTH,
    DOOR_WEST,
    DOOR_EAST
} DoorSide;

typedef struct
{
    int left;
    int top;
    int right;
    int bottom;
    int doorTileX;
    int doorTileY;
    DoorSide doorSide;
    bool doorOpen;
    float openTimer;
} Classroom;

static Classroom classrooms[MAX_CLASSROOMS];
static int classroomCount = 0;

// Scan bitmap for classroom floors (Green) and doors (Blue)
void LoadClassroomsFromBitmap(Color *mapPixels, int mapWidth, int mapHeight)
{
    classroomCount = 0;

    for (int y = 0; y < mapHeight; y++)
    {
        for (int x = 0; x < mapWidth; x++)
        {
            Color c = mapPixels[y * mapWidth + x];

            // Blue pixel represents a Door
            if (c.r == 0 && c.g == 0 && c.b == 255)
            {
                if (classroomCount >= MAX_CLASSROOMS) break;

                Classroom room = { 0 };
                room.doorTileX = x;
                room.doorTileY = y;
                room.doorOpen = false;
                room.openTimer = 0.0f;

                // Determine door orientation based on neighboring wall/floor tiles
                if (y > 0 && mapPixels[(y - 1) * mapWidth + x].g == 255)
                {
                    room.doorSide = DOOR_SOUTH; // Room is north of the door
                }
                else if (y < mapHeight - 1 && mapPixels[(y + 1) * mapWidth + x].g == 255)
                {
                    room.doorSide = DOOR_NORTH; // Room is south of the door
                }
                else if (x > 0 && mapPixels[y * mapWidth + (x - 1)].g == 255)
                {
                    room.doorSide = DOOR_EAST;  // Room is west of the door
                }
                else
                {
                    room.doorSide = DOOR_WEST;  // Room is east of the door
                }

                classrooms[classroomCount++] = room;
            }
        }
    }
}

static bool CheckClassroomCollision(Vector2 pos, float radius, Vector3 mapPosition);
static int FindNearbyClassroomDoor(Vector3 playerPosition, Vector3 mapPosition);
static void OpenClassroomDoor(int doorIndex);
static void ResetClassroomDoors(void);
static void UpdateClassroomDoors(float dt, Vector3 playerPosition, Vector3 cirnoPosition, Vector3 mapPosition);
static void DrawClassrooms(Vector3 mapPosition, Model doorModel, Model classroomFloorModel);

int main(void)
{
    const int screenWidth = 1280;
    const int screenHeight = 720;
	
	Initialize();
    InitWindow(screenWidth, screenHeight, "Baldi's Basics for PS3 by AcidNT3.1");
	init_sfx();

    Camera camera = { 0 };
    camera.position = (Vector3){ 0.2f, 0.4f, 0.4f };
    camera.target = (Vector3){ 0.185f, 0.4f, 0.0f };
    camera.up = (Vector3){ 0.0f, 1.0f, 0.0f };
    camera.fovy = 90.0f;
    camera.projection = CAMERA_PERSPECTIVE;

    Image imMap = LoadImage("/dev_hdd0/game/BALDI4PS3/USRDIR/data/map.png");
    Color *mapPixels = LoadImageColors(imMap);
    
    int mapWidth = imMap.width;
    int mapHeight = imMap.height;
	LoadClassroomsFromBitmap(mapPixels, mapWidth, mapHeight);
	
	Vector3 cirnoPos = { 6.7f, 0.0f, 6.7f };
	float cirnoSpeed = 2.9f;
	
    #define ADD_VERTEX(vx, vy, vz, tx, ty, nx, ny, nz) \
        mesh.vertices[vIdx++] = (vx); mesh.vertices[vIdx++] = (vy); mesh.vertices[vIdx++] = (vz); \
        mesh.texcoords[tIdx++] = (tx); mesh.texcoords[tIdx++] = (ty); \
        mesh.normals[nIdx++] = (nx); mesh.normals[nIdx++] = (ny); mesh.normals[nIdx++] = (nz);

    #define ADD_INDICES() \
        mesh.indices[iIdx++] = vertCounter;     mesh.indices[iIdx++] = vertCounter + 1; mesh.indices[iIdx++] = vertCounter + 2; \
        mesh.indices[iIdx++] = vertCounter + 2; mesh.indices[iIdx++] = vertCounter + 3; mesh.indices[iIdx++] = vertCounter; \
        vertCounter += 4;

    // 1. Pass 1: Count boundaries, ignoring internal room partitions
    int wallQuadCount = 0;
    for (int y = 0; y < mapHeight; y++)
    {
        for (int x = 0; x < mapWidth; x++)
        {
            Color current = mapPixels[y * mapWidth + x];
            
            // Check Right neighbor (Vertical wall)
            if (x < mapWidth - 1)
            {
                Color right = mapPixels[y * mapWidth + (x + 1)];
                if (current.r != right.r || current.g != right.g || current.b != right.b) 
                {
                    // SKIP inner walls: Only keep the boundary if one side is the outer void/background 
                    // (Assuming black {0,0,0} or specific color is the outer bounds, adjust if needed)
                    bool isOuterBoundary = (current.r == 0 && current.g == 0 && current.b == 0) || 
                                           (right.r == 0 && right.g == 0 && right.b == 0);

                    if (isOuterBoundary && !(current.b == 255 || right.b == 255)) 
                    {
                        wallQuadCount++; 
                    }
                }
            }
            
            // Check Bottom neighbor (Horizontal wall)
            if (y < mapHeight - 1)
            {
                Color bottom = mapPixels[(y + 1) * mapWidth + x];
                if (current.r != bottom.r || current.g != bottom.g || current.b != bottom.b)
                {
                    bool isOuterBoundary = (current.r == 0 && current.g == 0 && current.b == 0) || 
                                           (bottom.r == 0 && bottom.g == 0 && bottom.b == 0);

                    if (isOuterBoundary && !(current.b == 255 || bottom.b == 255))
                    {
                        wallQuadCount++;
                    }
                }
            }
        }
    }

    int vertexCount = wallQuadCount * 4;
    int triangleCount = wallQuadCount * 2;

    Mesh mesh = { 0 };
    mesh.vertexCount = vertexCount;
    mesh.triangleCount = triangleCount;
    mesh.vertices = (float *)MemAlloc(vertexCount * 3 * sizeof(float));
    mesh.texcoords = (float *)MemAlloc(vertexCount * 2 * sizeof(float));
    mesh.normals = (float *)MemAlloc(vertexCount * 3 * sizeof(float));
    mesh.indices = (unsigned short *)MemAlloc(triangleCount * 3 * sizeof(unsigned short));

    int vIdx = 0, tIdx = 0, nIdx = 0, iIdx = 0, vertCounter = 0;
    float wallHeight = 1.0f;

    // 2. Pass 2: Build the paper-thin planes only for outer perimeter lines
    for (int y = 0; y < mapHeight; y++)
    {
        for (int x = 0; x < mapWidth; x++)
        {
            Color current = mapPixels[y * mapWidth + x];
            
            float xLeft   = (float)x;
            float xRight  = (float)x + 1.0f;
            float zTop    = (float)y;
            float zBottom = (float)y + 1.0f;

            // Right neighbor boundary (Draws a Vertical plane on the X-axis)
            if (x < mapWidth - 1)
            {
                Color right = mapPixels[y * mapWidth + (x + 1)];
                if ((current.r != right.r || current.g != right.g || current.b != right.b) && !(current.b == 255 || right.b == 255))
                {
                    bool isOuterBoundary = (current.r == 0 && current.g == 0 && current.b == 0) || 
                                           (right.r == 0 && right.g == 0 && right.b == 0);

                    if (isOuterBoundary)
                    {
                        // Sits perfectly on the line between X and X+1
                        ADD_VERTEX(xRight, 0.0f,       zBottom, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f);
                        ADD_VERTEX(xRight, wallHeight, zBottom, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f);
                        ADD_VERTEX(xRight, wallHeight, zTop,    1.0f, 0.0f, 1.0f, 0.0f, 0.0f);
                        ADD_VERTEX(xRight, 0.0f,       zTop,    1.0f, 1.0f, 1.0f, 0.0f, 0.0f);
                        ADD_INDICES();
                    }
                }
            }

            // Bottom neighbor boundary (Draws a Horizontal plane on the Z-axis)
            if (y < mapHeight - 1)
            {
                Color bottom = mapPixels[(y + 1) * mapWidth + x];
                if ((current.r != bottom.r || current.g != bottom.g || current.b != bottom.b) && !(current.b == 255 || bottom.b == 255))
                {
                    bool isOuterBoundary = (current.r == 0 && current.g == 0 && current.b == 0) || 
                                           (bottom.r == 0 && bottom.g == 0 && bottom.b == 0);

                    if (isOuterBoundary)
                    {
                        // Sits perfectly on the line between Y and Y+1
                        ADD_VERTEX(xRight, 0.0f,       zBottom, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f);
                        ADD_VERTEX(xRight, wallHeight, zBottom, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f);
                        ADD_VERTEX(xLeft,  wallHeight, zBottom, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f);
                        ADD_VERTEX(xLeft,  0.0f,       zBottom, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f);
                        ADD_INDICES();
                    }
                }
            }
        }
    }

    UploadMesh(&mesh, false);
    Model WallModel = LoadModelFromMesh(mesh);

	float yaw = 0.0f;

	float moveSpeed = 3.0f;
	float mouseSensitivity = 2.5f;

	// Load your custom distinct wall textures
    Texture2D textureWall = LoadTexture("/dev_hdd0/game/BALDI4PS3/USRDIR/data/wall.png");
    Texture2D textureCeiling = LoadTexture("/dev_hdd0/game/BALDI4PS3/USRDIR/data/ceiling.png");
    Texture2D textureFloor = LoadTexture("/dev_hdd0/game/BALDI4PS3/USRDIR/data/floor.png");
    Texture2D textureFloor2 = LoadTexture("/dev_hdd0/game/BALDI4PS3/USRDIR/data/floor2.png");
    Texture2D textureDoor = LoadTexture("/dev_hdd0/game/BALDI4PS3/USRDIR/data/class_door.png");

    // Make sure they tile seamlessly across the grid coordinates
    SetTextureWrap(textureWall, TEXTURE_WRAP_REPEAT);
    SetTextureWrap(textureCeiling, TEXTURE_WRAP_REPEAT);
    SetTextureWrap(textureFloor, TEXTURE_WRAP_REPEAT);
    SetTextureWrap(textureFloor2, TEXTURE_WRAP_REPEAT);
	
    WallModel.materials[0].maps[MATERIAL_MAP_DIFFUSE].texture = textureWall;
    
    UnloadImage(imMap);
	
    Vector3 mapPosition = { -16.0f, 0.0f, -8.0f };
	
	Model model2 = LoadModel("/dev_hdd0/game/BALDI4PS3/USRDIR/data/beta/cirno.obj");
    Texture2D texture2 = LoadTexture("/dev_hdd0/game/BALDI4PS3/USRDIR/data/beta/cirno.png");
    model2.materials[0].maps[MATERIAL_MAP_DIFFUSE].texture = texture2;

    DisableCursor();
    SetTargetFPS(60);
	
	Mesh floorMesh = GenMeshPlane((float)mapWidth, (float)mapHeight, mapWidth, mapHeight);
	for (int i = 0; i < floorMesh.vertexCount; i++)
	{
		floorMesh.texcoords[i*2 + 0] *= mapWidth;
		floorMesh.texcoords[i*2 + 1] *= mapHeight;
	}

	UploadMesh(&floorMesh, false);
	Model floorModel = LoadModelFromMesh(floorMesh);
	
	floorModel.materials[0].maps[MATERIAL_MAP_DIFFUSE].texture = textureFloor;

	/* The classroom interiors are separate floor planes using the supplied floor2 texture. */
	Mesh classroomFloorMesh = GenMeshPlane(4.0f, 3.0f, 4, 3);
	UploadMesh(&classroomFloorMesh, false);
	Model classroomFloorModel = LoadModelFromMesh(classroomFloorMesh);
	classroomFloorModel.materials[0].maps[MATERIAL_MAP_DIFFUSE].texture = textureFloor2;

	/* A single vertical quad keeps the door completely flat, unlike DrawCube. */
	Mesh doorMesh = { 0 };
	doorMesh.vertexCount = 4;
	doorMesh.triangleCount = 2;
	doorMesh.vertices = (float *)MemAlloc(12 * sizeof(float));
	doorMesh.texcoords = (float *)MemAlloc(8 * sizeof(float));
	doorMesh.normals = (float *)MemAlloc(12 * sizeof(float));
	doorMesh.indices = (unsigned short *)MemAlloc(6 * sizeof(unsigned short));
	memcpy(doorMesh.vertices, (float[]){ -0.5f, 0.0f, 0.0f,  -0.5f, 1.0f, 0.0f,  0.5f, 1.0f, 0.0f,  0.5f, 0.0f, 0.0f }, 12 * sizeof(float));
	memcpy(doorMesh.texcoords, (float[]){ 0.0f, 1.0f,  0.0f, 0.0f,  1.0f, 0.0f,  1.0f, 1.0f }, 8 * sizeof(float));
	memcpy(doorMesh.normals, (float[]){ 0.0f, 0.0f, 1.0f,  0.0f, 0.0f, 1.0f,  0.0f, 0.0f, 1.0f,  0.0f, 0.0f, 1.0f }, 12 * sizeof(float));
	memcpy(doorMesh.indices, (unsigned short[]){ 0, 1, 2,  2, 3, 0 }, 6 * sizeof(unsigned short));
	UploadMesh(&doorMesh, false);
	Model doorModel = LoadModelFromMesh(doorMesh);
	doorModel.materials[0].maps[MATERIAL_MAP_DIFFUSE].texture = textureDoor;
	
	Model ceilingModel = LoadModelFromMesh(floorMesh);

	ceilingModel.materials[0].maps[MATERIAL_MAP_DIFFUSE].texture = textureCeiling;
	
	int nextTileX = 0;
	int nextTileY = 0;
	float pathTimer = 0.0f;
	
	GameScreen currentScreen = TITLE;
	
	float beatTimer = 0.0f;
	float beatValue = 0.0f;
	float bpm = 145.0f;
	
	float cirnoAngle = 0.0f;
	float pulse = 0.0f;
	bool play_bgm = false;
	
	bool bald_intro = true;
	
    while (!WindowShouldClose())
    {
		sysUtilCheckCallback();
		switch (currentScreen)
        {
			case GAME:
			{
				if(!play_bgm)
				{
					play_bgm = true;
					
					FILE *fp;
					fp = (FILE *)mem_open((char *)temp_ogg_bin, temp_ogg_bin_size);
					PlayAudiofd(fp, 0, AUDIO_INFINITE_TIME);
				}
				
				Vector3 oldCamPos = camera.position;

				float dt = GetFrameTime();

				float lx = GetGamepadAxisMovement(0, GAMEPAD_AXIS_LEFT_X);
				float ly = GetGamepadAxisMovement(0, GAMEPAD_AXIS_LEFT_Y);

				float rx = GetGamepadAxisMovement(0, GAMEPAD_AXIS_RIGHT_X);
				
				if (fabsf(lx) < 0.15f) lx = 0.0f;
				if (fabsf(ly) < 0.15f) ly = 0.0f;
				if (fabsf(rx) < 0.15f) rx = 0.0f;

				yaw -= rx * mouseSensitivity * dt;
				Vector3 forward = {sinf(yaw), 0.0f, cosf(yaw)};
				forward = Vector3Normalize(forward);
				
				float viewYaw = yaw;
				if (IsGamepadButtonDown(0, GAMEPAD_BUTTON_LEFT_TRIGGER_1)) viewYaw += PI;
				Vector3 viewForward = {sinf(viewYaw), 0.0f, cosf(viewYaw)};
				viewForward = Vector3Normalize(viewForward);
				
				Vector3 right = {-cosf(yaw ), 0.0f, sinf(yaw)};
				
				camera.position.x += forward.x * (-ly) * moveSpeed * dt;
				camera.position.z += forward.z * (-ly) * moveSpeed * dt;

				camera.position.x += right.x * lx * moveSpeed * dt;
				camera.position.z += right.z * lx * moveSpeed * dt;
				
				camera.position.y = 0.4f;
				camera.target = Vector3Add(camera.position, viewForward);

				int nearbyDoor = FindNearbyClassroomDoor(camera.position, mapPosition);
				if (nearbyDoor >= 0 && IsGamepadButtonPressed(0, GAMEPAD_BUTTON_RIGHT_FACE_DOWN))
				{
					if (classrooms[nearbyDoor].doorOpen)
					{
						classrooms[nearbyDoor].doorOpen = false;
						classrooms[nearbyDoor].openTimer = 0.0f;
					}
					else OpenClassroomDoor(nearbyDoor);
				}
				UpdateClassroomDoors(dt, camera.position, cirnoPos, mapPosition);
				
				Vector2 playerPos = { camera.position.x, camera.position.z };
				float Radius = 0.15f;
				
				if (CheckWallCollision(playerPos, Radius, mapPixels, mapWidth, mapHeight, mapPosition) ||
					CheckClassroomCollision(playerPos, Radius, mapPosition))
				{
					camera.position = oldCamPos;
				}
				
				//pathTimer += dt;
				
				int startX = (int)(cirnoPos.x - mapPosition.x);
				int startY = (int)(cirnoPos.z - mapPosition.z);

				int goalX = (int)(camera.position.x - mapPosition.x);
				int goalY = (int)(camera.position.z - mapPosition.z);
				
				if (pathTimer >= 0.1f)
				{
					pathTimer = 0.0f;
					
					startX = Clamp(startX, 0, mapWidth-1);
					startY = Clamp(startY, 0, mapHeight-1);
					goalX  = Clamp(goalX , 0, mapWidth-1);
					goalY  = Clamp(goalY , 0, mapHeight-1);

					if (FindPath(mapPixels, mapWidth, mapHeight, startX, startY, goalX, goalY))
					{
						GetNextTile(startX, startY, goalX, goalY, &nextTileX, &nextTileY);
					}
					else
					{
						nextTileX = startX;
						nextTileY = startY;
					}
				}
				
				float targetX;
				float targetZ;
				
				if (startX == goalX && startY == goalY)
				{
					targetX = camera.position.x;
					targetZ = camera.position.z;
				}
				else
				{
					targetX = mapPosition.x + nextTileX + 0.5f;
					targetZ = mapPosition.z + nextTileY + 0.5f;
				}

				float dx = targetX - cirnoPos.x;
				float dz = targetZ - cirnoPos.z;

				float dist = sqrtf(dx*dx + dz*dz);

				if (dist > 0.09f)
				{
					int cirnoDoor = FindNearbyClassroomDoor(cirnoPos, mapPosition);
					if (cirnoDoor >= 0) OpenClassroomDoor(cirnoDoor);

					dx /= dist;
					dz /= dist;

					float newX = cirnoPos.x + dx * cirnoSpeed * dt;
					float newZ = cirnoPos.z + dz * cirnoSpeed * dt;

					if (!CheckWallCollision((Vector2){newX, newZ}, Radius, mapPixels, mapWidth, mapHeight, mapPosition) &&
						!CheckClassroomCollision((Vector2){newX, newZ}, Radius, mapPosition))
					{
						cirnoPos.x = newX;
						cirnoPos.z = newZ;
					}
				}
				else
				{
					StopAudio();
					cirnoPos = (Vector3){ 6.7f, 0.0f, 6.7f };
					cirnoAngle = 0.0f;
					beatTimer = 0.0f;
					beatValue = 0.0f;
					nextTileX = 0;
					nextTileY = 0;
					pathTimer = 0.0f;
					yaw = 0.0f;
					camera.position = (Vector3){0.2f, 0.4f, 0.4f};
					camera.target = (Vector3){0.185f, 0.4f, 0.0f};
					camera.up = (Vector3){0.0f, 1.0f, 0.0f};
					camera.fovy = 90.0f;
					play_bgm = false;
					bald_intro = true;
					ResetClassroomDoors();
					currentScreen = TITLE;
				}

				//cirnoAngle = atan2f(camera.position.x - cirnoPos.x, camera.position.z - cirnoPos.z) * RAD2DEG;
				cirnoAngle -= 6.7f;
				//cirnoAngle += 180.0f;
				
				beatTimer += dt;

				float beatLength = 60.0f / bpm;
				beatValue = fmodf(beatTimer, beatLength) / beatLength;
				pulse = sinf(beatValue * PI);
				break;
			}
			case TITLE:
			{
				ResetClassroomDoors();
				if(bald_intro)
				{
					Intro_Play();
					bald_intro = false;
				}
			
				if(IsGamepadButtonPressed(0, GAMEPAD_BUTTON_MIDDLE_RIGHT))
				{
					StopAudio();
					currentScreen = GAME;
				}
				break;
			}
			default: break;
		}
		
		if(play_bgm && GetTimeAudio() >= 185450) SetTimeAudio(0);
		
        BeginDrawing();

            ClearBackground(RAYWHITE);

			switch (currentScreen)
			{
				case GAME:
				{
					BeginMode3D(camera);
						rlDisableBackfaceCulling();
							DrawModel(floorModel, (Vector3){mapPosition.x + mapWidth/2.0f, 0.0f, mapPosition.z + mapHeight/2.0f}, 1.0f, WHITE);
							
							DrawModel(WallModel, mapPosition, 1.0f, WHITE);
							DrawClassrooms(mapPosition, doorModel, classroomFloorModel);
							
							DrawModelEx(model2, cirnoPos, (Vector3){0,1,0}, cirnoAngle, (Vector3){0.5f, 0.5f - pulse*0.2f, 0.5f}, WHITE);
							
							DrawModel(ceilingModel, (Vector3){mapPosition.x + mapWidth/2.0f, wallHeight, mapPosition.z + mapHeight/2.0f}, 2.0f, WHITE);
						rlEnableBackfaceCulling();
					EndMode3D();
					
					break;
				}
				case TITLE:
				{
					DrawText("BALDI'S BASICS FOR PS3 by AcidNT3.1", 240, 120, 60, BLACK);
					DrawText("PRESS START!", 240, 220, 60, BLACK);
					DrawText("What's new?\n"
							"* Fixed Back view behaviour\n"
							"* Changed music\n"
							"+ Cirno now kills you\n"
							"+ Classrooms (Preview)", 240, 440, 40, BLACK);
					break;
				}
				default: break;
			}
			
			DrawText(version, 10, 10, 30, BLACK);
            DrawFPS(10, 50);
        EndDrawing();
    }
    CloseWindow();
    return 0;
}

static int FindNearbyClassroomDoor(Vector3 playerPosition, Vector3 mapPosition)
{
    int nearest = -1;
    float nearestDistanceSq = 1.25f * 1.25f;

    for (int i = 0; i < classroomCount; i++)
    {
        Classroom *room = &classrooms[i];
        float doorX = mapPosition.x + room->doorTileX + 0.5f;
        float doorZ = mapPosition.z + room->doorTileY + 0.5f;
        
        float dx = playerPosition.x - doorX;
        float dz = playerPosition.z - doorZ;
        float distanceSq = dx * dx + dz * dz;

        if (distanceSq < nearestDistanceSq)
        {
            nearestDistanceSq = distanceSq;
            nearest = i;
        }
    }

    return nearest;
}

static void OpenClassroomDoor(int doorIndex)
{
    if (doorIndex < 0 || doorIndex >= classroomCount) return;

    classrooms[doorIndex].doorOpen = true;
    classrooms[doorIndex].openTimer = 3.0f;
}

static void ResetClassroomDoors(void)
{
    for (int i = 0; i < classroomCount; i++)
    {
        classrooms[i].doorOpen = false;
        classrooms[i].openTimer = 0.0f;
    }
}

static void UpdateClassroomDoors(float dt, Vector3 playerPosition, Vector3 cirnoPosition, Vector3 mapPosition)
{
    for (int i = 0; i < classroomCount; i++)
    {
        Classroom *room = &classrooms[i];
        if (!room->doorOpen) continue;

        room->openTimer -= dt;
        if (room->openTimer > 0.0f) continue;

        float doorX = mapPosition.x + room->doorTileX + 0.5f;
        float doorZ = mapPosition.z + room->doorTileY + 0.5f;
        
        float playerX = playerPosition.x - doorX;
        float playerZ = playerPosition.z - doorZ;
        float cirnoX = cirnoPosition.x - doorX;
        float cirnoZ = cirnoPosition.z - doorZ;

        /* Do not close a door through either character. */
        if ((playerX * playerX + playerZ * playerZ < 0.70f * 0.70f) ||
            (cirnoX * cirnoX + cirnoZ * cirnoZ < 0.70f * 0.70f))
        {
            room->openTimer = 0.10f;
        }
        else 
        {
            room->doorOpen = false;
        }
    }
}

static bool CheckClassroomCollision(Vector2 pos, float radius, Vector3 mapPosition)
{
    for (int i = 0; i < classroomCount; i++)
    {
        Classroom *room = &classrooms[i];
        
        float doorX = mapPosition.x + room->doorTileX;
        float doorZ = mapPosition.z + room->doorTileY;

        Rectangle doorRec;
        if (room->doorSide == DOOR_NORTH)
        {
            doorRec = (Rectangle){ doorX, doorZ, 1.0f, 0.05f };
        }
        else if (room->doorSide == DOOR_SOUTH)
        {
            doorRec = (Rectangle){ doorX, doorZ + 0.95f, 1.0f, 0.05f };
        }
        else if (room->doorSide == DOOR_WEST)
        {
            doorRec = (Rectangle){ doorX, doorZ, 0.05f, 1.0f };
        }
        else 
        {
            doorRec = (Rectangle){ doorX + 0.95f, doorZ, 0.05f, 1.0f };
        }

        if (!room->doorOpen && CheckCollisionCircleRec(pos, radius, doorRec))
        {
            return true;
        }
    }

    return false;
}

static void DrawClassrooms(Vector3 mapPosition, Model doorModel, Model classroomFloorModel)
{
    for (int i = 0; i < classroomCount; i++)
    {
        Classroom *room = &classrooms[i];
        
        float tileX = mapPosition.x + room->doorTileX;
        float tileZ = mapPosition.z + room->doorTileY;
        
        float doorX = tileX;
        float doorZ = tileZ;
        float rotationAngle = 0.0f;

        if (room->doorSide == DOOR_SOUTH) 
        {
            doorX = tileX + 0.5f;
            doorZ = tileZ + 1.0f;
            rotationAngle = 0.0f;
        }
        else if (room->doorSide == DOOR_NORTH)
        {
            doorX = tileX + 0.5f;
            doorZ = tileZ + 0.0f;
            rotationAngle = 180.0f;
        }
        else if (room->doorSide == DOOR_EAST)
        {
            doorX = tileX + 1.0f;
            doorZ = tileZ + 0.5f;
            rotationAngle = 90.0f;
        }
        else if (room->doorSide == DOOR_WEST)
        {
            doorX = tileX + 0.0f;
            doorZ = tileZ + 0.5f;
            rotationAngle = -90.0f;
        }

        if (!room->doorOpen)
        {
            DrawModelEx(doorModel, (Vector3){ doorX, 0.0f, doorZ }, (Vector3){ 0, 1, 0 }, rotationAngle, (Vector3){ 1, 1, 1 }, WHITE);
        }
        else
        {
            DrawModelEx(doorModel, (Vector3){ doorX, -2.0f, doorZ }, (Vector3){ 0, 1, 0 }, rotationAngle, (Vector3){ 1, 1, 1 }, WHITE);
        }
    }
}