/*
 * Baldi's Basics PS3 - original 3D school-hall prototype.
 * PSL1GHT + Tiny3D. All geometry is generated in code.
 */
#include <string.h>
#include <math.h>
#include <io/pad.h>
#include <sysutil/sysutil.h>
#include <tiny3d.h>
#include <matrix.h>

typedef enum { SCREEN_TITLE=0, SCREEN_GAME, SCREEN_LOST, SCREEN_WIN } GameScreen;
static float player_x=0.0f, travel=0.0f, enemy_z=13.0f;
static int notebooks=0;
static GameScreen screen=SCREEN_TITLE;
static const float notebook_z[7]={5.0f,10.0f,15.0f,20.0f,25.0f,30.0f,35.0f};
static int notebook_taken[7]={0,0,0,0,0,0,0};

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
    Quad(x,y,z,X,y,z,X,Y,z,x,Y,z,color);
    Quad(x,y,Z,x,Y,Z,X,Y,Z,X,y,Z,color);
    Quad(x,y,z,x,y,Z,X,y,Z,X,y,z,color);
    Quad(x,Y,z,X,Y,z,X,Y,Z,x,Y,Z,color);
    Quad(x,y,z,x,Y,z,x,Y,Z,x,y,Z,color);
    Quad(X,y,z,X,y,Z,X,Y,Z,X,Y,z,color);
}

static void ResetGame(void)
{
    int i;
    player_x=0.0f; travel=0.0f; enemy_z=13.0f; notebooks=0;
    for(i=0;i<7;i++) notebook_taken[i]=0;
    screen=SCREEN_GAME;
}

static void DrawCorridor(void)
{
    float offset=fmodf(travel,4.0f);
    int i;
    Quad(-4,-1,1,4,-1,1,4,-1,42,-4,-1,42,0x777777ff);
    Quad(-4,3,1,-4,3,42,4,3,42,4,3,1,0xd9d4baff);
    Quad(-4,-1,1,-4,3,1,-4,3,42,-4,-1,42,0x999999ff);
    Quad(4,-1,1,4,-1,42,4,3,42,4,3,1,0x999999ff);
    for(i=0;i<10;i++) {
        float z=3.0f+(float)i*4.0f-offset;
        if(z<1.0f || z>41.0f) continue;
        Box(-3.96f,-0.8f,z,0.05f,2.2f,1.3f,0x3e6b9fff);
        Box(3.91f,-0.8f,z+1.0f,0.05f,2.2f,1.3f,0x3e6b9fff);
    }
    /* Classroom doors */
    for(i=0;i<4;i++) {
        float z=7.0f+(float)i*9.0f-offset;
        if(z>1.0f && z<40.0f) {
            Box(-3.88f,-0.9f,z,0.10f,2.0f,2.2f,0x70452fff);
            Box(3.78f,-0.9f,z+4.0f,0.10f,2.0f,2.2f,0x70452fff);
        }
    }
}

static void DrawTeacher(float z)
{
    float x=-player_x;
    Box(x-0.34f,-0.15f,z,0.68f,1.20f,0.34f,0x397b45ff);
    Box(x-0.25f,1.05f,z+0.02f,0.50f,0.52f,0.35f,0xd8b38aff);
    Box(x-0.29f,-0.75f,z+0.04f,0.22f,0.60f,0.24f,0x30303aff);
    Box(x+0.07f,-0.75f,z+0.04f,0.22f,0.60f,0.24f,0x30303aff);
    /* Face details */
    Box(x-0.15f,1.34f,z-0.015f,0.055f,0.055f,0.025f,0x202020ff);
    Box(x+0.09f,1.34f,z-0.015f,0.055f,0.055f,0.025f,0x202020ff);
}

static void DrawNotebooks(void)
{
    int i;
    for(i=0;i<7;i++) {
        float z=notebook_z[i]-travel;
        if(!notebook_taken[i] && z>0.8f && z<38.0f) {
            float x=(i%2==0)?-1.45f:1.45f;
            Box(x-0.22f,0.15f,z,0.44f,0.52f,0.10f,0x2478d0ff);
            Box(x-0.16f,0.22f,z-0.015f,0.025f,0.38f,0.025f,0xffffffff);
        }
    }
}

static void DrawHud(void)
{
    int i;
    tiny3d_Project2D();
    Quad(12,12,0,250,12,0,250,48,0,12,48,0,0x111111cc);
    for(i=0;i<7;i++) {
        u32 c=(i<notebooks)?0x36c86aff:0x777777ff;
        Quad(22+i*31,22,0,44+i*31,22,0,44+i*31,39,0,22+i*31,39,0,c);
    }
    Quad(540,18,0,780,18,0,780,30,0,540,30,0,0x222222cc);
    {
        float bar=enemy_z*14.0f;
        if(bar>230.0f) bar=230.0f;
        if(bar<0.0f) bar=0.0f;
        Quad(545,21,0,545+bar,21,0,545+bar,27,0,545,27,0,0xd94a42ff);
    }
}

static void DrawMessage(u32 color)
{
    tiny3d_Project2D();
    Quad(100,130,0,748,130,0,748,360,0,100,360,0,0x18251fee);
    Quad(125,160,0,723,160,0,723,330,0,125,330,0,color);
    Quad(190,95,0,658,95,0,658,112,0,190,112,0,0xe8dcaaff);
}

static void DrawGame(void)
{
    MATRIX projection=MatrixProjPerspective(72.0f,(Video_aspect==1)?(4.0f/3.0f):(16.0f/9.0f),0.1f,90.0f);
    MATRIX view=MatrixIdentity();
    tiny3d_Project3D();
    tiny3d_SetProjectionMatrix(&projection);
    tiny3d_SetMatrixModelView(&view);
    DrawCorridor();
    DrawNotebooks();
    DrawTeacher(enemy_z);
    DrawHud();
}

static void DrawTitle(void)
{
    tiny3d_Project2D();
    Quad(0,0,0,848,0,0,848,480,0,0,480,0,0x263a2cff);
    Quad(100,105,0,748,105,0,748,375,0,100,375,0,0xe8dcaaff);
    Quad(145,145,0,703,145,0,703,165,0,145,165,0,0x397b45ff);
    Quad(220,215,0,628,215,0,628,235,0,220,235,0,0x397b45ff);
    Quad(250,270,0,598,270,0,598,290,0,250,290,0,0x397b45ff);
}

int main(void)
{
    padInfo padinfo;
    padData paddata;
    memset(&padinfo,0,sizeof(padinfo));
    memset(&paddata,0,sizeof(paddata));
    ioPadInit(7);
    tiny3d_Init(2*1024*1024);

    while(1) {
        const float step=0.075f;
        int i;
        sysUtilCheckCallback();
        ioPadGetInfo(&padinfo);
        if(padinfo.status[0]) {
            ioPadGetData(0,&paddata);
            if(paddata.BTN_START && screen!=SCREEN_GAME) ResetGame();
            if(paddata.BTN_CIRCLE && screen==SCREEN_GAME) screen=SCREEN_TITLE;
            if(screen==SCREEN_GAME) {
                if(paddata.BTN_UP) travel+=step;
                if(paddata.BTN_DOWN && travel>0.0f) travel-=step;
                if(paddata.BTN_LEFT && player_x>-2.0f) player_x-=step;
                if(paddata.BTN_RIGHT && player_x<2.0f) player_x+=step;
            }
        }
        if(screen==SCREEN_GAME) {
            for(i=0;i<7;i++) {
                float z=notebook_z[i]-travel;
                float x=(i%2==0)?-1.45f:1.45f;
                if(!notebook_taken[i] && z>0.0f && z<1.25f &&
                   fabsf(player_x-x)<0.75f) {
                    notebook_taken[i]=1;
                    notebooks++;
                }
            }
            enemy_z-=0.0035f+(float)notebooks*0.0007f;
            if(enemy_z<2.0f) screen=SCREEN_LOST;
            if(notebooks>=7) screen=SCREEN_WIN;
        }
        tiny3d_Clear(0xffb8c4c8,TINY3D_CLEAR_ALL);
        if(screen==SCREEN_TITLE) DrawTitle();
        else if(screen==SCREEN_GAME) DrawGame();
        else if(screen==SCREEN_LOST) DrawMessage(0x9b3939ff);
        else DrawMessage(0x397b45ff);
        tiny3d_Flip();
    }
    ioPadEnd();
    tiny3d_Exit();
    return 0;
}
