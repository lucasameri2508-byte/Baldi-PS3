/*

welcome to the source code.
eh.
i dont care anymore.
im lowkey tired of developing this shit.
i literally lost any last motivation doing it.
please play my other projects. you wouldnt regret it.
thanks for understanding.

its now hidden from acidps3 store (hidden, but not removed.)

acidnt3.1

*/

char version[] = "ALPHA 0.0.2";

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

#include "mapgrid.h"

static inline bool IsRoomFloor(Color c) { return c.r == 0 && c.g == 255 && c.b == 0; }

static bool CheckClassroomCollision(Vector2 pos, float radius, Vector3 mapPosition);
static int FindNearbyClassroomDoor(Vector3 playerPosition, Vector3 mapPosition);
static void OpenClassroomDoor(int doorIndex);
static void ResetClassroomDoors(void);
static void UpdateClassroomDoors(float dt, Vector3 playerPosition, Vector3 cirnoPosition, Vector3 mapPosition);
static void DrawClassrooms(Vector3 mapPosition, Model doorModel);

/* Lets the grid code treat closed classroom doors as walls. */
static bool ClassroomBlockedCb(Vector2 pos, float radius, void *user)
{
    return CheckClassroomCollision(pos, radius, *(Vector3 *)user);
}

/* ---------------------------------------------------------------- mesh building */

typedef struct
{
    Mesh mesh;
    int quads;
    int maxQuads;
} MeshBuilder;

static void MB_Begin(MeshBuilder *mb, int maxQuads)
{
    memset(mb, 0, sizeof(*mb));
    if (maxQuads < 1) maxQuads = 1;
    if (maxQuads * 4 > 65535) maxQuads = 65535 / 4;   /* unsigned short indices */
    mb->maxQuads = maxQuads;
    mb->mesh.vertices  = (float *)MemAlloc(maxQuads * 4 * 3 * sizeof(float));
    mb->mesh.texcoords = (float *)MemAlloc(maxQuads * 4 * 2 * sizeof(float));
    mb->mesh.normals   = (float *)MemAlloc(maxQuads * 4 * 3 * sizeof(float));
    mb->mesh.indices   = (unsigned short *)MemAlloc(maxQuads * 6 * sizeof(unsigned short));
}

/* a = bottom-left, b = top-left, c = top-right, d = bottom-right (texture 0..1 across the quad) */
static void MB_Quad(MeshBuilder *mb, Vector3 a, Vector3 b, Vector3 c, Vector3 d, Vector3 n)
{
    if (mb->quads >= mb->maxQuads) return;

    Vector3 v[4]  = { a, b, c, d };
    float uv[8]   = { 0, 1,  0, 0,  1, 0,  1, 1 };
    int base      = mb->quads * 4;

    for (int i = 0; i < 4; i++)
    {
        mb->mesh.vertices[(base + i) * 3 + 0] = v[i].x;
        mb->mesh.vertices[(base + i) * 3 + 1] = v[i].y;
        mb->mesh.vertices[(base + i) * 3 + 2] = v[i].z;
        mb->mesh.normals[(base + i) * 3 + 0]  = n.x;
        mb->mesh.normals[(base + i) * 3 + 1]  = n.y;
        mb->mesh.normals[(base + i) * 3 + 2]  = n.z;
        mb->mesh.texcoords[(base + i) * 2 + 0] = uv[i * 2 + 0];
        mb->mesh.texcoords[(base + i) * 2 + 1] = uv[i * 2 + 1];
    }

    int ii = mb->quads * 6;
    mb->mesh.indices[ii + 0] = (unsigned short)(base + 0);
    mb->mesh.indices[ii + 1] = (unsigned short)(base + 1);
    mb->mesh.indices[ii + 2] = (unsigned short)(base + 2);
    mb->mesh.indices[ii + 3] = (unsigned short)(base + 2);
    mb->mesh.indices[ii + 4] = (unsigned short)(base + 3);
    mb->mesh.indices[ii + 5] = (unsigned short)(base + 0);
    mb->quads++;
}

static Mesh MB_Finish(MeshBuilder *mb)
{
    mb->mesh.vertexCount   = mb->quads * 4;
    mb->mesh.triangleCount = mb->quads * 2;
    UploadMesh(&mb->mesh, false);
    return mb->mesh;
}

static bool FacesFirst(TileKind a, TileKind b, const Color *px, int w, int h, int ax, int ay, int bx, int by)
{
    /* which side of a wall panel the normal points to: the open side / the hallway side */
    if (a == TILE_SOLID) return false;
    if (b == TILE_SOLID) return true;
	if (a == TILE_ROOM && b == TILE_ROOM) return !TileIsSolid(px, w, h, ax, ay);
    return a == TILE_HALL;
}

/*
 * Thin double-sided wall panels, like the real game: one flat quad on every tile edge that
 * EdgeIsWall() says is a wall (hall <-> classroom except at the door, and anything next to the
 * outer wall). Classroom walls are NOT blocks any more - the red tiles are just room floor.
 */
static Mesh BuildWallMesh(const Color *px, int w, int h, float wallH)
{
    MeshBuilder mb;
    MB_Begin(&mb, (w - 1) * h + w * (h - 1));

    for (int y = 0; y < h; y++)
    {
        for (int x = 0; x < w; x++)
        {
            TileKind k = TileKindAt(px, w, h, x, y);

            if (x < w - 1)
            {
                TileKind r = TileKindAt(px, w, h, x + 1, y);
                if (EdgeIsWall(k, r))
                {
                    float X = (float)x + 1.0f, zT = (float)y, zB = (float)y + 1.0f;
                    Vector3 n = { FacesFirst(k, r, px, w, h, x, y, x + 1, y) ? -1.0f : 1.0f, 0.0f, 0.0f };
                    MB_Quad(&mb, (Vector3){X, 0, zB}, (Vector3){X, wallH, zB},
                                 (Vector3){X, wallH, zT}, (Vector3){X, 0, zT}, n);
                }
            }

            if (y < h - 1)
            {
                TileKind bot = TileKindAt(px, w, h, x, y + 1);
                if (EdgeIsWall(k, bot))
                {
                    float Z = (float)y + 1.0f, xL = (float)x, xR = (float)x + 1.0f;
                    Vector3 n = { 0.0f, 0.0f, FacesFirst(k, bot, px, w, h, x, y, x, y + 1) ? -1.0f : 1.0f };
                    MB_Quad(&mb, (Vector3){xR, 0, Z}, (Vector3){xR, wallH, Z},
                                 (Vector3){xL, wallH, Z}, (Vector3){xL, 0, Z}, n);
                }
            }
        }
    }
    return MB_Finish(&mb);
}

typedef enum { TILES_HALL, TILES_ROOM, TILES_ALL_WALKABLE } TileSet;

/* One quad per tile, texture repeats once per tile. Room set = classroom floor + door tile. */
static Mesh BuildFloorMesh(const Color *px, int w, int h, TileSet set, float y, float normalY)
{
    MeshBuilder mb;
    MB_Begin(&mb, w * h);

    for (int ty = 0; ty < h; ty++)
    {
        for (int tx = 0; tx < w; tx++)
        {
            TileKind k = TileKindAt(px, w, h, tx, ty);
            if (k == TILE_SOLID) continue;

            bool room = (k == TILE_ROOM || k == TILE_DOOR);
            if (set == TILES_HALL && room) continue;
            if (set == TILES_ROOM && !room) continue;

            float x0 = (float)tx, x1 = (float)tx + 1.0f, z0 = (float)ty, z1 = (float)ty + 1.0f;
            MB_Quad(&mb, (Vector3){x0, y, z1}, (Vector3){x0, y, z0}, (Vector3){x1, y, z0}, (Vector3){x1, y, z1}, (Vector3){0.0f, normalY, 0.0f});
        }
    }
    return MB_Finish(&mb);
}

#define CIRNO_RADIUS      0.15f
#define CIRNO_CATCH_DIST  0.40f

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
                if (y > 0 && IsRoomFloor(mapPixels[(y - 1) * mapWidth + x]))
                {
                    room.doorSide = DOOR_SOUTH; // Room is north of the door
                }
                else if (y < mapHeight - 1 && IsRoomFloor(mapPixels[(y + 1) * mapWidth + x]))
                {
                    room.doorSide = DOOR_NORTH; // Room is south of the door
                }
                else if (x > 0 && IsRoomFloor(mapPixels[y * mapWidth + (x - 1)]))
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

int main(void)
{
    const int screenWidth = 1280;
    const int screenHeight = 720;

    Initialize();
    InitWindow(screenWidth, screenHeight, "man fuck this shit.");
    init_sfx();

    Camera camera = { 0 };
    camera.position = (Vector3){ -32.0f + 30.5f, 0.5f, -28.0f + 20.5f };
    camera.target = (Vector3){ 0.185f, 0.5f, 0.0f };
    camera.up = (Vector3){ 0.0f, 1.0f, 0.0f };
    camera.fovy = 90.0f;
    camera.projection = CAMERA_PERSPECTIVE;

    Image imMap = LoadImage("/dev_hdd0/game/BALDI4PS3/USRDIR/data/map.png");
    Color *mapPixels = LoadImageColors(imMap);

    int mapWidth = imMap.width;
    int mapHeight = imMap.height;
    LoadClassroomsFromBitmap(mapPixels, mapWidth, mapHeight);

    const Vector3 cirnoStart = { -32.0f + 30.5f, 0.0f, -28.0f + 6.5f };
    Chaser cirno;
    ChaserReset(&cirno, cirnoStart);
    float cirnoSpeed = 2.9f;

    float wallHeight = 1.0f;
    Vector3 mapPosition = { -32.0f, 0.0f, -28.0f };

    /* Load textures */
    Texture2D textureWall = LoadTexture("/dev_hdd0/game/BALDI4PS3/USRDIR/data/wall.png");
    Texture2D textureCeiling = LoadTexture("/dev_hdd0/game/BALDI4PS3/USRDIR/data/ceiling.png");
    Texture2D textureFloor = LoadTexture("/dev_hdd0/game/BALDI4PS3/USRDIR/data/floor.png");
    Texture2D textureFloor2 = LoadTexture("/dev_hdd0/game/BALDI4PS3/USRDIR/data/floor2.png");
    Texture2D textureDoor = LoadTexture("/dev_hdd0/game/BALDI4PS3/USRDIR/data/class_door.png");

    /* Walls, floors and ceiling are all built from the bitmap, in map-local coordinates
       (drawn at mapPosition). */
    Model WallModel = LoadModelFromMesh(BuildWallMesh(mapPixels, mapWidth, mapHeight, wallHeight));
    WallModel.materials[0].maps[MATERIAL_MAP_DIFFUSE].texture = textureWall;

    Model floorModel = LoadModelFromMesh(BuildFloorMesh(mapPixels, mapWidth, mapHeight, TILES_HALL, 0.0f, 1.0f));
    floorModel.materials[0].maps[MATERIAL_MAP_DIFFUSE].texture = textureFloor;

    Model classroomFloorModel = LoadModelFromMesh(BuildFloorMesh(mapPixels, mapWidth, mapHeight, TILES_ROOM, 0.0f, 1.0f));
    classroomFloorModel.materials[0].maps[MATERIAL_MAP_DIFFUSE].texture = textureFloor2;

    Model ceilingModel = LoadModelFromMesh(BuildFloorMesh(mapPixels, mapWidth, mapHeight, TILES_ALL_WALKABLE, wallHeight, -1.0f));
    ceilingModel.materials[0].maps[MATERIAL_MAP_DIFFUSE].texture = textureCeiling;

    UnloadImage(imMap);

    float yaw = 0.0f;
    float moveSpeed = 3.0f;
    float mouseSensitivity = 2.5f;

    Model model2 = LoadModel("/dev_hdd0/game/BALDI4PS3/USRDIR/data/beta/cirno.obj");
    Texture2D texture2 = LoadTexture("/dev_hdd0/game/BALDI4PS3/USRDIR/data/beta/cirno.png");
    model2.materials[0].maps[MATERIAL_MAP_DIFFUSE].texture = texture2;

    DisableCursor();
    SetTargetFPS(60);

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

                float dt = GetFrameTime();
                if (dt > 0.05f) dt = 0.05f;   /* a lag spike must not teleport anyone through geometry */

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

                Vector3 right = {-cosf(yaw), 0.0f, sinf(yaw)};

                /* Doors */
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
                UpdateClassroomDoors(dt, camera.position, cirno.pos, mapPosition);

                /* Player movement: slides along walls instead of stopping dead */
                Vector2 move = { forward.x * (-ly) + right.x * lx, forward.z * (-ly) + right.z * lx };
                float moveLen = sqrtf(move.x * move.x + move.y * move.y);
                if (moveLen > 1.0f) { move.x /= moveLen; move.y /= moveLen; }
                move.x *= moveSpeed * dt;
                move.y *= moveSpeed * dt;

                Vector2 playerPos = { camera.position.x, camera.position.z };
                float Radius = CIRNO_RADIUS;
                GridMoveCircle(&playerPos, move, Radius, mapPixels, mapWidth, mapHeight, mapPosition, ClassroomBlockedCb, &mapPosition);

                camera.position.x = playerPos.x;
                camera.position.z = playerPos.y;
                camera.position.y = 0.4f;
                camera.target = Vector3Add(camera.position, viewForward);

                /* Cirno */
                int cirnoDoor = FindNearbyClassroomDoor(cirno.pos, mapPosition);
                if (cirnoDoor >= 0) OpenClassroomDoor(cirnoDoor);

                ChaserUpdate(&cirno, playerPos, cirnoSpeed, Radius, dt, mapPixels, mapWidth, mapHeight, mapPosition, ClassroomBlockedCb, &mapPosition);

                float cdx = camera.position.x - cirno.pos.x;
                float cdz = camera.position.z - cirno.pos.z;

                if (cdx * cdx + cdz * cdz < CIRNO_CATCH_DIST * CIRNO_CATCH_DIST)
                {
                    StopAudio();
                    ChaserReset(&cirno, cirnoStart);
                    cirnoAngle = 0.0f;
                    beatTimer = 0.0f;
                    beatValue = 0.0f;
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

                cirnoAngle = fmodf(cirnoAngle - 402.0f * dt, 360.0f);   /* 6.7 deg/frame at 60 fps, but frame-rate independent */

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

        if(play_bgm && (GetTimeAudio() >= 185450)) SetTimeAudio(0);

        BeginDrawing();
            ClearBackground(RAYWHITE);
            switch (currentScreen)
            {
                case GAME:
                {
                    BeginMode3D(camera);
                        rlDisableBackfaceCulling();
                            DrawModel(floorModel, mapPosition, 1.0f, WHITE);
                            DrawModel(classroomFloorModel, mapPosition, 1.0f, WHITE);
                            DrawModel(WallModel, mapPosition, 1.0f, WHITE);
                            DrawClassrooms(mapPosition, doorModel);

                            DrawModelEx(model2, cirno.pos, (Vector3){0,1,0}, cirnoAngle, (Vector3){0.5f, 0.5f - pulse*0.2f, 0.5f}, WHITE);

                            DrawModel(ceilingModel, mapPosition, 1.0f, WHITE);
                        rlEnableBackfaceCulling();
                    EndMode3D();

                    break;
                }
                case TITLE:
                {
                    DrawText("BALDI'S BASICS FOR PS3", 240, 120, 60, BLACK);
                    DrawText("PRESS START!", 240, 220, 60, BLACK);
                    DrawText("What's new?\n"
                            "idk. it got canceled cuz im tired of this project ngl", 240, 440, 30, BLACK);
                    DrawText("made by acidnt3.1 productions", 240, 620, 30, BLACK);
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
        if ((playerX * playerX + playerZ * playerZ < 0.70f * 0.70f) || (cirnoX * cirnoX + cirnoZ * cirnoZ < 0.70f * 0.70f))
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
            doorRec = (Rectangle){ doorX, doorZ - 0.03f, 1.0f, 0.06f };
        }
        else if (room->doorSide == DOOR_SOUTH)
        {
            doorRec = (Rectangle){ doorX, doorZ + 0.97f, 1.0f, 0.06f };
        }
        else if (room->doorSide == DOOR_WEST)
        {
            doorRec = (Rectangle){ doorX - 0.03f, doorZ, 0.06f, 1.0f };
        }
        else 
        {
            doorRec = (Rectangle){ doorX + 0.97f, doorZ, 0.06f, 1.0f };
        }

        if (!room->doorOpen && CheckCollisionCircleRec(pos, radius, doorRec))
        {
            return true;
        }
    }

    return false;
}

static void DrawClassrooms(Vector3 mapPosition, Model doorModel)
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
