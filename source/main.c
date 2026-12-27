/*
 * Baldi's Basics PS3 - fresh 3D prototype
 * Original code and procedural placeholder geometry.
 */
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <io/pad.h>
#include <sysutil/sysutil.h>
#include <tiny3d.h>
#include <matrix.h>

typedef enum { SCREEN_TITLE = 0, SCREEN_GAME } GameScreen;
static float player_x = 0.0f, travel = 0.0f, enemy_z = 10.0f;
static GameScreen screen = SCREEN_TITLE;

static void Quad(float ax,float ay,float az,float bx,float by,float bz,
                 float cx,float cy,float cz,float dx,float dy,float dz,u32 color)
{
    tiny3d_SetPolygon(TINY3D_QUADS);
    tiny3d_VertexPos(ax,ay,az); tiny3d_VertexColor(color);
    tiny3d_VertexPos(bx,by,bz); tiny3d_VertexPos(cx,cy,cz);
    tiny3d_VertexPos(dx,dy,dz); tiny3d_End();
}

static void Box(float x,float y,float z,float w,float h,float d,u32 color)
{
    float X=x+w,Y=y+h,Z=z+d;
    Quad(x,y,z, X,y,z, X,Y,z, x,Y,z, color);
    Quad(x,y,Z, x,Y,Z, X,Y,Z, X,y,Z, color);
    Quad(x,y,z, x,y,Z, X,y,Z, X,y,z, color);
    Quad(x,Y,z, X,Y,z, X,Y,Z, x,Y,Z, color);
    Quad(x,y,z, x,Y,z, x,Y,Z, x,y,Z, color);
    Quad(X,y,z, X,y,Z, X,Y,Z, X,Y,z, color);
}

static void DrawCorridor(void)
{
    float offset=fmodf(travel,4.0f);
    int i;
    Quad(-4-player_x,-1,1, 4-player_x,-1,1, 4-player_x,-1,22, -4-player_x,-1,22, 0x777777ff);
    Quad(-4-player_x,3,1, -4-player_x,3,22, 4-player_x,3,22, 4-player_x,3,1, 0xd9d4baff);
    Quad(-4-player_x,-1,1, -4-player_x,3,1, -4-player_x,3,22, -4-player_x,-1,22, 0x9b9b9bff);
    Quad(4-player_x,-1,1, 4-player_x,-1,22, 4-player_x,3,22, 4-player_x,3,1, 0x9b9b9bff);
    for(i=0;i<5;i++) {
        float z=3.0f+(float)i*4.0f-offset;
        if(z<1.0f || z>21.0f) continue;
        Box(-3.96f-player_x,-0.8f,z,0.05f,2.2f,1.3f,0x3e6b9fff);
        Box(3.91f-player_x,-0.8f,z+1.0f,0.05f,2.2f,1.3f,0x3e6b9fff);
    }
}

static void DrawTeacher(float z)
{
    float x=-player_x;
    Box(x-0.35f,-0.15f,z,0.70f,1.25f,0.35f,0x397b45ff);
    Box(x-0.25f,1.10f,z+0.02f,0.50f,0.55f,0.35f,0xd8b38aff);
    Box(x-0.30f,-0.75f,z+0.04f,0.22f,0.60f,0.24f,0x30303aff);
    Box(x+0.08f,-0.75f,z+0.04f,0.22f,0.60f,0.24f,0x30303aff);
}

static void DrawTitle(void)
{
    tiny3d_Project2D();
    Quad(100,130,0, 748,130,0, 748,360,0, 100,360,0, 0x263a2cff);
    Quad(130,170,0, 718,170,0, 718,320,0, 130,320,0, 0xe8dcaaff);
    Quad(190,365,0, 658,365,0, 658,390,0, 190,390,0, 0x397b45ff);
}

static void DrawGame(void)
{
    MATRIX projection=MatrixProjPerspective(72.0f,(Video_aspect==1)?(4.0f/3.0f):(16.0f/9.0f),0.1f,80.0f);
    MATRIX view=MatrixIdentity();
    tiny3d_Project3D();
    tiny3d_SetProjectionMatrix(&projection);
    tiny3d_SetMatrixModelView(&view);
    DrawCorridor();
    DrawTeacher(enemy_z-fmodf(travel,3.0f));
}

int main(void)
{
    PadInfo padinfo;
    PadData paddata;
    int running=1;
    memset(&padinfo,0,sizeof(padinfo));
    memset(&paddata,0,sizeof(paddata));
    ioPadInit(7);
    tiny3d_Init(2*1024*1024);

    while(running) {
        const float step=0.055f;
        sysUtilCheckCallback();
        ioPadGetInfo(&padinfo);
        if(padinfo.status[0]) {
            ioPadGetData(0,&paddata);
            if(paddata.BTN_START && screen==SCREEN_TITLE) {
                screen=SCREEN_GAME; travel=0.0f; player_x=0.0f;
            }
            if(paddata.BTN_CIRCLE && screen==SCREEN_GAME) screen=SCREEN_TITLE;
            if(screen==SCREEN_GAME) {
                if(paddata.BTN_UP) travel+=step;
                if(paddata.BTN_DOWN && travel>0.0f) travel-=step;
                if(paddata.BTN_LEFT && player_x>-2.0f) player_x-=step;
                if(paddata.BTN_RIGHT && player_x<2.0f) player_x+=step;
            }
        }
        if(screen==SCREEN_GAME) {
            enemy_z-=0.0015f;
            if(enemy_z<4.0f) enemy_z=10.0f;
        }
        tiny3d_Clear(0xffb8c4c8,TINY3D_CLEAR_ALL);
        if(screen==SCREEN_TITLE) DrawTitle(); else DrawGame();
        tiny3d_Flip();
    }
    ioPadEnd();
    tiny3d_Exit();
    return 0;
}
