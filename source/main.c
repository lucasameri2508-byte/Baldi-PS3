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

typedef enum GameScreen { TITLE = 0, GAME } GameScreen;

typedef struct
{
    short x;
    short y;
} BFSNode;

#define MAX_MAP_W 256
#define MAX_MAP_H 256
#define MAX_QUEUE (MAX_MAP_W*MAX_MAP_H)

bool visited[MAX_MAP_H][MAX_MAP_W];

short parentX[MAX_MAP_H][MAX_MAP_W];
short parentY[MAX_MAP_H][MAX_MAP_W];

BFSNode queue[MAX_QUEUE];

bool CheckWallCollision(Vector2 pos, float radius,
                        Color *mapPixels,
                        int mapWidth,
                        int mapHeight,
                        Vector3 mapPosition)
{
    int cellX = (int)(pos.x - mapPosition.x + 0.5f);
    int cellY = (int)(pos.y - mapPosition.z + 0.5f);

    if (cellX < 0) cellX = 0;
    else if (cellX >= mapWidth) cellX = mapWidth - 1;

    if (cellY < 0) cellY = 0;
    else if (cellY >= mapHeight) cellY = mapHeight - 1;

    for (int y = cellY - 1; y <= cellY + 1; y++)
    {
        if (y < 0 || y >= mapHeight) continue;

        for (int x = cellX - 1; x <= cellX + 1; x++)
        {
            if (x < 0 || x >= mapWidth) continue;

            if (mapPixels[y * mapWidth + x].r == 255)
            {
                float blockLeft   = mapPosition.x + (float)x;
                float blockRight  = blockLeft + 1.0f;
                float blockTop    = mapPosition.z + (float)y;
                float blockBottom = blockTop + 1.0f;

                if ((x == 0 || mapPixels[y * mapWidth + (x - 1)].r != 255) &&
                    CheckCollisionCircleRec(pos, radius,
                        (Rectangle){ blockLeft - 0.05f, blockTop, 0.05f, 1.0f }))
                    return true;

                if ((x == mapWidth - 1 || mapPixels[y * mapWidth + (x + 1)].r != 255) &&
                    CheckCollisionCircleRec(pos, radius,
                        (Rectangle){ blockRight, blockTop, 0.05f, 1.0f }))
                    return true;

                if ((y == 0 || mapPixels[(y - 1) * mapWidth + x].r != 255) &&
                    CheckCollisionCircleRec(pos, radius,
                        (Rectangle){ blockLeft, blockTop - 0.05f, 1.0f, 0.05f }))
                    return true;

                if ((y == mapHeight - 1 || mapPixels[(y + 1) * mapWidth + x].r != 255) &&
                    CheckCollisionCircleRec(pos, radius,
                        (Rectangle){ blockLeft, blockBottom, 1.0f, 0.05f }))
                    return true;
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
            // Already at destination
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

int main(void)
{
    const int screenWidth = 1280;
    const int screenHeight = 720;
	
	Initialize();
    InitWindow(screenWidth, screenHeight, "Baldi's Basics for PS3 by AcidNT3.1");

    Camera camera = { 0 };
    camera.position = (Vector3){ 0.2f, 0.4f, 0.2f };
    camera.target = (Vector3){ 0.185f, 0.4f, 0.0f };
    camera.up = (Vector3){ 0.0f, 1.0f, 0.0f };
    camera.fovy = 90.0f;
    camera.projection = CAMERA_PERSPECTIVE;

    Image imMap = LoadImage("/dev_hdd0/game/BALDI4PS3/USRDIR/data/map.png");
    Color *mapPixels = LoadImageColors(imMap);
    
    int mapWidth = imMap.width;
    int mapHeight = imMap.height;
	
	Vector3 cirnoPos = { 6.7f, 0.0f, 6.7f };
	float cirnoSpeed = 2.9f;
    
    int wallQuadCount = 0;
    for (int y = 0; y < mapHeight; y++)
    {
        for (int x = 0; x < mapWidth; x++)
        {
            if (mapPixels[y * mapWidth + x].r == 255)
            {
                if (x == 0 || mapPixels[y * mapWidth + (x - 1)].r != 255) wallQuadCount++;
                if (x == (mapWidth - 1) || mapPixels[y * mapWidth + (x + 1)].r != 255) wallQuadCount++;
                if (y == 0 || mapPixels[(y - 1) * mapWidth + x].r != 255) wallQuadCount++;
                if (y == (mapHeight - 1) || mapPixels[(y + 1) * mapWidth + x].r != 255) wallQuadCount++;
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

    int vIdx = 0;
    int tIdx = 0;
    int nIdx = 0;
    int iIdx = 0;
    int vertCounter = 0;

    #define ADD_VERTEX(vx, vy, vz, tx, ty, nx, ny, nz) \
        mesh.vertices[vIdx++] = (vx); mesh.vertices[vIdx++] = (vy); mesh.vertices[vIdx++] = (vz); \
        mesh.texcoords[tIdx++] = (tx); mesh.texcoords[tIdx++] = (ty); \
        mesh.normals[nIdx++] = (nx); mesh.normals[nIdx++] = (ny); mesh.normals[nIdx++] = (nz);

    #define ADD_INDICES() \
        mesh.indices[iIdx++] = vertCounter;     mesh.indices[iIdx++] = vertCounter + 1; mesh.indices[iIdx++] = vertCounter + 2; \
        mesh.indices[iIdx++] = vertCounter + 2; mesh.indices[iIdx++] = vertCounter + 3; mesh.indices[iIdx++] = vertCounter; \
        vertCounter += 4;

    // 3. Build the walls procedurally
    float wallHeight = 1.0f;
	float yaw = 0.0f;

	float moveSpeed = 3.0f;
	float mouseSensitivity = 2.5f;

    for (int y = 0; y < mapHeight; y++)
    {
        for (int x = 0; x < mapWidth; x++)
        {
            if (mapPixels[y * mapWidth + x].r == 255)
            {
                float xLeft   = (float)x;
                float xRight  = (float)x + 1.0f;
                float zTop    = (float)y;
                float zBottom = (float)y + 1.0f;

                // WEST FACE (Facing Left: -1, 0, 0)
                if (x == 0 || mapPixels[y * mapWidth + (x - 1)].r != 255)
                {
                    ADD_VERTEX(xLeft, 0.0f,       zBottom, 0.0f, 1.0f, -1.0f, 0.0f, 0.0f);
                    ADD_VERTEX(xLeft, wallHeight, zBottom, 0.0f, 0.0f, -1.0f, 0.0f, 0.0f);
                    ADD_VERTEX(xLeft, wallHeight, zTop,    1.0f, 0.0f, -1.0f, 0.0f, 0.0f);
                    ADD_VERTEX(xLeft, 0.0f,       zTop,    1.0f, 1.0f, -1.0f, 0.0f, 0.0f);
                    ADD_INDICES();
                }
                // EAST FACE (Facing Right: 1, 0, 0)
                if (x == (mapWidth - 1) || mapPixels[y * mapWidth + (x + 1)].r != 255)
                {
                    ADD_VERTEX(xRight, 0.0f,       zTop,    0.0f, 1.0f, 1.0f, 0.0f, 0.0f);
                    ADD_VERTEX(xRight, wallHeight, zTop,    0.0f, 0.0f, 1.0f, 0.0f, 0.0f);
                    ADD_VERTEX(xRight, wallHeight, zBottom, 1.0f, 0.0f, 1.0f, 0.0f, 0.0f);
                    ADD_VERTEX(xRight, 0.0f,       zBottom, 1.0f, 1.0f, 1.0f, 0.0f, 0.0f);
                    ADD_INDICES();
                }
                // NORTH FACE (Facing Up/Forward: 0, 0, -1)
                if (y == 0 || mapPixels[(y - 1) * mapWidth + x].r != 255)
                {
                    ADD_VERTEX(xRight, 0.0f,       zTop, 0.0f, 1.0f, 0.0f, 0.0f, -1.0f);
                    ADD_VERTEX(xRight, wallHeight, zTop, 0.0f, 0.0f, 0.0f, 0.0f, -1.0f);
                    ADD_VERTEX(xLeft,  wallHeight, zTop, 1.0f, 0.0f, 0.0f, 0.0f, -1.0f);
                    ADD_VERTEX(xLeft,  0.0f,       zTop, 1.0f, 1.0f, 0.0f, 0.0f, -1.0f);
                    ADD_INDICES();
                }
                // SOUTH FACE (Facing Down/Backward: 0, 0, 1)
                if (y == (mapHeight - 1) || mapPixels[(y + 1) * mapWidth + x].r != 255)
                {
                    ADD_VERTEX(xLeft,  0.0f,       zBottom, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f);
                    ADD_VERTEX(xLeft,  wallHeight, zBottom, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f);
                    ADD_VERTEX(xRight, wallHeight, zBottom, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f);
                    ADD_VERTEX(xRight, 0.0f,       zBottom, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f);
                    ADD_INDICES();
                }
            }
        }
    }

    // 4. Send the new wall mesh buffers over to the GPU
    UploadMesh(&mesh, false);
    Model WallModel = LoadModelFromMesh(mesh);

	// Load your custom distinct wall textures
    Texture2D textureWall = LoadTexture("/dev_hdd0/game/BALDI4PS3/USRDIR/data/wall.png");
    Texture2D textureCeiling = LoadTexture("/dev_hdd0/game/BALDI4PS3/USRDIR/data/ceiling.png");
    Texture2D textureFloor = LoadTexture("/dev_hdd0/game/BALDI4PS3/USRDIR/data/floor.png");
    Texture2D textureFloor2 = LoadTexture("/dev_hdd0/game/BALDI4PS3/USRDIR/data/floor2.png");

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
	bool play_bgm = true;
	
    while (!WindowShouldClose())
    {
		switch (currentScreen)
        {
			case GAME:
			{
				if(play_bgm)
				{
					play_bgm = false;
					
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
				
				float viewYaw = yaw;

				if (IsGamepadButtonDown(0, GAMEPAD_BUTTON_LEFT_TRIGGER_1))
				{
					viewYaw += PI;
				}
				
				Vector3 forward = {sinf(viewYaw), 0.0f, cosf(viewYaw)};
				forward = Vector3Normalize(forward);
				Vector3 right = {-cosf(yaw ), 0.0f, sinf(yaw)};
				
				camera.position.x += forward.x * (-ly) * moveSpeed * dt;
				camera.position.z += forward.z * (-ly) * moveSpeed * dt;

				camera.position.x += right.x * lx * moveSpeed * dt;
				camera.position.z += right.z * lx * moveSpeed * dt;
				
				camera.position.y = 0.4f;
				camera.target = Vector3Add(camera.position, forward);
				
				Vector2 playerPos = { camera.position.x, camera.position.z };
				float Radius = 0.15f;
				
				if (CheckWallCollision(playerPos, Radius, mapPixels, mapWidth, mapHeight, mapPosition))
				{
					camera.position = oldCamPos;
				}
				
				camera.target.x = camera.position.x + forward.x;
				camera.target.y = camera.position.y;
				camera.target.z = camera.position.z + forward.z;
				
				pathTimer += dt;
				
				if (pathTimer >= 0.05f)
				{
					pathTimer = 0.0f;

					int startX = (int)(cirnoPos.x - mapPosition.x);
					int startY = (int)(cirnoPos.z - mapPosition.z);

					int goalX = (int)(camera.position.x - mapPosition.x);
					int goalY = (int)(camera.position.z - mapPosition.z);
					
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
				
				float targetX = mapPosition.x + nextTileX + 0.5f;
				float targetZ = mapPosition.z + nextTileY + 0.5f;

				float dx = targetX - cirnoPos.x;
				float dz = targetZ - cirnoPos.z;

				float dist = sqrtf(dx*dx + dz*dz);

				if (dist > 0.02f)
				{
					dx /= dist;
					dz /= dist;

					float newX = cirnoPos.x + dx * cirnoSpeed * dt;
					float newZ = cirnoPos.z + dz * cirnoSpeed * dt;

					if (!CheckWallCollision((Vector2){newX, newZ}, Radius, mapPixels, mapWidth, mapHeight, mapPosition))
					{
						cirnoPos.x = newX;
						cirnoPos.z = newZ;
					}
				}

				cirnoAngle = atan2f(camera.position.x - cirnoPos.x, camera.position.z - cirnoPos.z) * RAD2DEG;
				cirnoAngle -= 67.0f;
				cirnoAngle += 180.0f;
				
				beatTimer += dt;

				float beatLength = 60.0f / bpm;

				// 0..1 every beat
				beatValue = fmodf(beatTimer, beatLength) / beatLength;

				// Smooth pulse
				pulse = sinf(beatValue * PI);
				
				s32 temp_t = GetTimeAudio();
				if(temp_t >= 26488-50) SetTimeAudio(185392-50);
				
				break;
			}
			case TITLE:
			{
				if(IsGamepadButtonPressed(0, GAMEPAD_BUTTON_MIDDLE_RIGHT))
				{
					currentScreen = GAME;
				}
				break;
			}
			default: break;
		}
		
		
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
							
							DrawModelEx(model2, cirnoPos, (Vector3){0,1,0}, cirnoAngle, (Vector3){0.5f, 0.5f - pulse*0.1f, 0.5f}, WHITE);
							
							DrawModel(ceilingModel, (Vector3){mapPosition.x + mapWidth/2.0f, wallHeight, mapPosition.z + mapHeight/2.0f}, 2.0f, WHITE);
						rlEnableBackfaceCulling();
					EndMode3D();
					
					char buf[64];
					sprintf(buf, "Next: %d %d", nextTileX, nextTileY);
					DrawText(buf, 10, 60, 20, RED);
					break;
				}
				case TITLE:
				{
					DrawText("PRESS START!", 120, 120, 60, BLACK);
					break;
				}
				default: break;
			}
			DrawText("BALDI'S BASICS FOR PS3 REWRITING TEST 0", 10, 90, 20, BLACK);
			
            DrawFPS(10, 10);
        EndDrawing();
    }
    // UnloadModel(model2);
    // UnloadModel(WallModel);
    // UnloadModel(floorModel);
    // UnloadModel(ceilingModel);
    // UnloadTexture(textureWall);
    // UnloadTexture(textureCeiling);
    // UnloadTexture(textureFloor);
    // UnloadTexture(textureFloor2);
    // UnloadTexture(texture2);
    // UnloadImageColors(mapPixels);
    CloseWindow();
    return 0;
}