/*
 * BALDI'S BASICS PS3 - original school-horror game prototype
 * PSL1GHT + Tiny3D. Original procedural geometry and pixel-style patterns.
 * No game-extracted sprites, textures, sounds or models are used.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <io/pad.h>
#include <sysutil/sysutil.h>
#include <sysmodule/sysmodule.h>
#include <pngdec/pngdec.h>
#include <tiny3d.h>
#include <matrix.h>

typedef enum {
    SCREEN_TITLE=0, SCREEN_GAME, SCREEN_PAUSE, SCREEN_LOST, SCREEN_WIN
} GameScreen;

static GameScreen screen=SCREEN_TITLE;
static float player_x=0.0f;
static float travel=0.0f;
static float enemy_x=0.0f;
static float enemy_z=17.0f;
static float stamina=100.0f;
static int notebooks=0;
static int time_left=180;
static int frame_counter=0;
static int second_counter=0;
static int sprinting=0;
static int notebook_taken[7]={0,0,0,0,0,0,0};
static int item_taken[3]={0,0,0};
static const float notebook_world[7]={7.0f,15.0f,23.0f,31.0f,39.0f,47.0f,55.0f};
static const float item_world[3]={11.0f,27.0f,43.0f};
static const float notebook_x[7]={-1.45f,1.45f,-1.45f,1.45f,-1.45f,1.45f,0.0f};
static const float item_x[3]={1.45f,-1.45f,1.45f};

/* Optional user-supplied PNGs. Missing files safely fall back to procedural art. */
#define MAX_TEACHER_FRAMES 8
static pngData teacher_textures[MAX_TEACHER_FRAMES];
static u32 teacher_texture_offsets[MAX_TEACHER_FRAMES];
static int teacher_texture_count=0;
static pngData notebook_texture;
static pngData title_texture;
static pngData floor_texture;
static pngData wall_texture;
static u32 notebook_texture_offset=0;
static u32 title_texture_offset=0;
static u32 floor_texture_offset=0;
static u32 wall_texture_offset=0;
static int notebook_texture_ready=0;
static int title_texture_ready=0;
static int floor_texture_ready=0;
static int wall_texture_ready=0;
static u32 *texture_cursor=NULL;
static u32 texture_memory_remaining=0;

static int LoadOptionalTexture(const char *path,pngData *texture,u32 *offset)
{
    u32 bytes,aligned;
    if(!path || !texture || !offset || !texture_cursor) return 0;
    memset(texture,0,sizeof(*texture));
    if(pngLoadFromFile(path,texture)!=0 || !texture->bmp_out)
        return 0;
    bytes=texture->pitch*texture->height;
    aligned=(bytes+15U)&~15U;
    if(bytes==0 || aligned>texture_memory_remaining) {
        free(texture->bmp_out);
        texture->bmp_out=NULL;
        return 0;
    }
    memcpy(texture_cursor,texture->bmp_out,bytes);
    free(texture->bmp_out);
    texture->bmp_out=NULL;
    *offset=tiny3d_TextureOffset(texture_cursor);
    texture_cursor+=aligned/4U;
    texture_memory_remaining-=aligned;
    return 1;
}

static void LoadOptionalGameTextures(void)
{
    char path[192];
    int i;
    void *memory;
    if(sysModuleLoad(SYSMODULE_PNGDEC)!=0) return;
    memory=tiny3d_AllocTexture(8U*1024U*1024U);
    if(!memory) return;
    texture_cursor=(u32 *)memory;
    texture_memory_remaining=8U*1024U*1024U;

    /* Consecutive teacher_000.png ... teacher_007.png frames form an animation. */
    for(i=0;i<MAX_TEACHER_FRAMES;i++) {
        sprintf(path,
            "/dev_hdd0/game/BALDI0001/USRDIR/assets/generated/characters/teacher/teacher_%03d.png",i);
        if(!LoadOptionalTexture(path,&teacher_textures[i],&teacher_texture_offsets[i]))
            break;
        teacher_texture_count++;
    }

    notebook_texture_ready=LoadOptionalTexture(
        "/dev_hdd0/game/BALDI0001/USRDIR/assets/generated/items/notebook/notebook_000.png",
        &notebook_texture,&notebook_texture_offset);
    title_texture_ready=LoadOptionalTexture(
        "/dev_hdd0/game/BALDI0001/USRDIR/assets/generated/ui/title/title_000.png",
        &title_texture,&title_texture_offset);
    floor_texture_ready=LoadOptionalTexture(
        "/dev_hdd0/game/BALDI0001/USRDIR/assets/generated/environment/floor/floor_000.png",
        &floor_texture,&floor_texture_offset);
    wall_texture_ready=LoadOptionalTexture(
        "/dev_hdd0/game/BALDI0001/USRDIR/assets/generated/environment/wall/wall_000.png",
        &wall_texture,&wall_texture_offset);
}

static void DrawTexturedSprite3D(float center_x,float bottom_y,float z,
                                 float width,float height,
                                 const pngData *texture,u32 texture_offset)
{
    float left=center_x-width*0.5f;
    float right=center_x+width*0.5f;
    float top=bottom_y+height;
    tiny3d_SetTexture(0,texture_offset,texture->width,texture->height,
                      texture->pitch,TINY3D_TEX_FORMAT_A8R8G8B8,TEXTURE_LINEAR);
    tiny3d_SetPolygon(TINY3D_QUADS);
    tiny3d_VertexPos(left,bottom_y,z);
    tiny3d_VertexColor(0xffffffff);
    tiny3d_VertexTexture(0.0f,1.0f);
    tiny3d_VertexPos(right,bottom_y,z);
    tiny3d_VertexTexture(1.0f,1.0f);
    tiny3d_VertexPos(right,top,z);
    tiny3d_VertexTexture(1.0f,0.0f);
    tiny3d_VertexPos(left,top,z);
    tiny3d_VertexTexture(0.0f,0.0f);
    tiny3d_End();
}

static void DrawTexturedSprite2D(float x,float y,float width,float height,
                                 const pngData *texture,u32 texture_offset)
{
    tiny3d_SetTexture(0,texture_offset,texture->width,texture->height,
                      texture->pitch,TINY3D_TEX_FORMAT_A8R8G8B8,TEXTURE_LINEAR);
    tiny3d_SetPolygon(TINY3D_QUADS);
    tiny3d_VertexPos(x,y,0);
    tiny3d_VertexColor(0xffffffff);
    tiny3d_VertexTexture(0.0f,0.0f);
    tiny3d_VertexPos(x+width,y,0);
    tiny3d_VertexTexture(1.0f,0.0f);
    tiny3d_VertexPos(x+width,y+height,0);
    tiny3d_VertexTexture(1.0f,1.0f);
    tiny3d_VertexPos(x,y+height,0);
    tiny3d_VertexTexture(0.0f,1.0f);
    tiny3d_End();
}

static void DrawTexturedQuad3D(
    float ax,float ay,float az,float bx,float by,float bz,
    float cx,float cy,float cz,float dx,float dy,float dz,
    float u_repeat,float v_repeat,const pngData *texture,u32 texture_offset)
{
    tiny3d_SetTextureWrap(0,texture_offset,texture->width,texture->height,
        texture->pitch,TINY3D_TEX_FORMAT_A8R8G8B8,
        TEXTWRAP_REPEAT,TEXTWRAP_REPEAT,TEXTURE_LINEAR);
    tiny3d_SetPolygon(TINY3D_QUADS);
    tiny3d_VertexPos(ax,ay,az); tiny3d_VertexColor(0xffffffff); tiny3d_VertexTexture(0,0);
    tiny3d_VertexPos(bx,by,bz); tiny3d_VertexTexture(u_repeat,0);
    tiny3d_VertexPos(cx,cy,cz); tiny3d_VertexTexture(u_repeat,v_repeat);
    tiny3d_VertexPos(dx,dy,dz); tiny3d_VertexTexture(0,v_repeat);
    tiny3d_End();
}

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

static void Rect2D(float x,float y,float w,float h,u32 color)
{
    Quad(x,y,0,x+w,y,0,x+w,y+h,0,x,y+h,0,color);
}

/* Compact 5x7 bitmap font: A-Z, 0-9, colon, dash, exclamation,
   question mark, period and space. This font is original to this project. */
static const unsigned char font5x7[42][7]={
    {14,17,17,31,17,17,17}, {30,17,17,30,17,17,30},
    {14,17,16,16,16,17,14}, {30,17,17,17,17,17,30},
    {31,16,16,30,16,16,31}, {31,16,16,30,16,16,16},
    {14,17,16,23,17,17,15}, {17,17,17,31,17,17,17},
    {14,4,4,4,4,4,14}, {7,2,2,2,18,18,12},
    {17,18,20,24,20,18,17}, {16,16,16,16,16,16,31},
    {17,27,21,21,17,17,17}, {17,25,21,19,17,17,17},
    {14,17,17,17,17,17,14}, {30,17,17,30,16,16,16},
    {14,17,17,17,21,18,13}, {30,17,17,30,20,18,17},
    {15,16,16,14,1,1,30}, {31,4,4,4,4,4,4},
    {17,17,17,17,17,17,14}, {17,17,17,17,17,10,4},
    {17,17,17,21,21,21,10}, {17,17,10,4,10,17,17},
    {17,17,10,4,4,4,4}, {31,1,2,4,8,16,31},
    {14,17,19,21,25,17,14}, {4,12,4,4,4,4,14},
    {14,17,1,2,4,8,31}, {30,1,1,14,1,1,30},
    {2,6,10,18,31,2,2}, {31,16,16,30,1,1,30},
    {14,16,16,30,17,17,14}, {31,1,2,4,8,8,8},
    {14,17,17,14,17,17,14}, {14,17,17,15,1,1,14},
    {0,4,4,0,4,4,0}, {0,0,0,31,0,0,0},
    {4,4,4,4,4,0,4}, {14,17,1,2,4,0,4},
    {0,0,0,0,0,12,12}, {0,0,0,0,0,0,0}
};

static int GlyphIndex(char c)
{
    if(c>='a' && c<='z') c=(char)(c-'a'+'A');
    if(c>='A' && c<='Z') return c-'A';
    if(c>='0' && c<='9') return 26+(c-'0');
    if(c==':') return 36;
    if(c=='-') return 37;
    if(c=='!') return 38;
    if(c=='?') return 39;
    if(c=='.') return 40;
    return 41;
}

static void DrawText(float x,float y,const char *text,float scale,u32 color)
{
    int i,row,col;
    for(i=0;text[i];i++) {
        int glyph=GlyphIndex(text[i]);
        for(row=0;row<7;row++) {
            unsigned char bits=font5x7[glyph][row];
            for(col=0;col<5;col++) {
                if(bits & (1<<(4-col)))
                    Rect2D(x+(float)(i*6+col)*scale,
                           y+(float)row*scale,
                           scale*0.82f,scale*0.82f,color);
            }
        }
    }
}

static void DrawCentered(float center_x,float y,const char *text,float scale,u32 color)
{
    float width=(float)strlen(text)*6.0f*scale;
    DrawText(center_x-width*0.5f,y,text,scale,color);
}

static void ResetGame(void)
{
    int i;
    player_x=0.0f; travel=0.0f;
    enemy_x=0.0f; enemy_z=17.0f;
    stamina=100.0f; notebooks=0;
    time_left=180; frame_counter=0; second_counter=0;
    for(i=0;i<7;i++) notebook_taken[i]=0;
    for(i=0;i<3;i++) item_taken[i]=0;
    screen=SCREEN_GAME;
}

static void DrawFloor(void)
{
    int ztile,xtile;
    float phase=fmodf(travel,2.0f);
    if(floor_texture_ready) {
        DrawTexturedQuad3D(-4,-0.99f,1,4,-0.99f,1,4,-0.99f,46,-4,-0.99f,46,
                           4.0f,22.0f,&floor_texture,floor_texture_offset);
        return;
    }
    for(ztile=0;ztile<23;ztile++) {
        float z=1.0f+(float)ztile*2.0f-phase;
        for(xtile=0;xtile<4;xtile++) {
            float x=-4.0f+(float)xtile*2.0f;
            u32 c=((ztile+xtile)&1)?0x99958aff:0xb4afa0ff;
            Quad(x,-0.99f,z,x+2.0f,-0.99f,z,
                 x+2.0f,-0.99f,z+2.0f,x,-0.99f,z+2.0f,c);
            Box(x,-1.015f,z,0.018f,0.018f,2.0f,0x6f6b64ff);
        }
    }
}

static void DrawCeilingAndWalls(void)
{
    int i;
    float phase=fmodf(travel,8.0f);
    Quad(-4,3,1,-4,3,46,4,3,46,4,3,1,0xe0ddcfff);
    if(wall_texture_ready) {
        DrawTexturedQuad3D(-4,-1,1,-4,3,1,-4,3,46,-4,-1,46,
                           1.0f,12.0f,&wall_texture,wall_texture_offset);
        DrawTexturedQuad3D(4,-1,1,4,-1,46,4,3,46,4,3,1,
                           1.0f,12.0f,&wall_texture,wall_texture_offset);
    } else {
        Quad(-4,-1,1,-4,3,1,-4,3,46,-4,-1,46,0xd6d0bfff);
        Quad(4,-1,1,4,-1,46,4,3,46,4,3,1,0xd6d0bfff);
    }
    /* Lower wall panels, baseboards and ceiling light fixtures. */
    Box(-3.96f,-0.95f,1,0.055f,0.55f,45,0x9b8e76ff);
    Box(3.905f,-0.95f,1,0.055f,0.55f,45,0x9b8e76ff);
    for(i=0;i<6;i++) {
        float z=3.0f+(float)i*8.0f-phase;
        if(z>0.5f && z<45.0f) {
            Box(-0.85f,2.94f,z,1.70f,0.025f,0.72f,0xf9f0caff);
            Box(-0.76f,2.90f,z+0.08f,1.52f,0.025f,0.54f,0xfff8dcff);
            Box(-3.94f,-0.15f,z,0.04f,0.045f,2.5f,0xeee5ceff);
            Box(3.90f,-0.15f,z+3.0f,0.04f,0.045f,2.5f,0xeee5ceff);
        }
    }
    /* Narrow colored strips create a hand-built school wall pattern. */
    for(i=0;i<10;i++) {
        float z=2.0f+(float)i*4.0f-fmodf(travel,4.0f);
        if(z>0.5f && z<45.0f) {
            Box(-3.94f,0.95f,z,0.035f,0.045f,1.0f,0x6d8d9fff);
            Box(3.90f,0.95f,z+1.8f,0.035f,0.045f,1.0f,0x6d8d9fff);
        }
    }
}

static void DrawDoor(float side,float z)
{
    float x=(side<0.0f)?-3.86f:3.74f;
    u32 wood=0x76503aff;
    Box(x,-0.96f,z,0.12f,2.10f,2.25f,wood);
    Box(x+(side<0.0f?0.12f:-0.08f),-0.88f,z+0.12f,
        0.045f,1.88f,2.00f,0x956548ff);
    Box(x+(side<0.0f?0.17f:-0.13f),0.34f,z+0.42f,
        0.025f,0.55f,1.05f,0x9fc4caff);
    Box(x+(side<0.0f?0.20f:-0.16f),0.31f,z+0.38f,
        0.02f,0.035f,1.13f,0xd8e8e7ff);
    Box(x+(side<0.0f?0.20f:-0.16f),-0.42f,z+1.70f,
        0.035f,0.10f,0.10f,0xe8c46aff);
    Box(x+(side<0.0f?0.19f:-0.15f),1.20f,z+0.65f,
        0.045f,0.28f,0.90f,0xe8e0cfff);
}

static void DrawHallwayProps(void)
{
    int i;
    float phase=fmodf(travel,12.0f);
    for(i=0;i<4;i++) {
        float z=4.0f+(float)i*12.0f-phase;
        if(z>0.5f && z<43.0f) {
            DrawDoor(-1.0f,z);
            DrawDoor(1.0f,z+5.0f);
            /* Original classroom notice boards. */
            Box(-3.91f,1.20f,z+3.0f,0.06f,0.92f,1.30f,0x5b785cff);
            Box(-3.84f,1.28f,z+3.10f,0.025f,0.76f,1.10f,0xf1e7cfff);
            Box(3.85f,1.18f,z+8.15f,0.06f,0.98f,1.25f,0x8d604dff);
            Box(3.78f,1.27f,z+8.25f,0.025f,0.80f,1.05f,0xf0dfbaff);
        }
    }
}

static void DrawNotebook(float x,float z,int index)
{
    float bob=sinf((float)frame_counter*0.08f+(float)index)*0.08f;
    float px=x-player_x;
    if(notebook_texture_ready) {
        DrawTexturedSprite3D(px,0.02f+bob,z-0.03f,0.78f,0.82f,
                             &notebook_texture,notebook_texture_offset);
        return;
    }
    Box(px-0.25f,0.10f+bob,z,0.50f,0.57f,0.12f,0x246bc0ff);
    Box(px-0.20f,0.15f+bob,z-0.015f,0.40f,0.47f,0.025f,0xf5edceff);
    Box(px-0.15f,0.22f+bob,z-0.035f,0.025f,0.30f,0.025f,0x327ac5ff);
    Box(px-0.08f,0.44f+bob,z-0.035f,0.22f,0.025f,0.025f,0x444444ff);
}

static void DrawPickups(void)
{
    int i;
    for(i=0;i<7;i++) {
        float z=notebook_world[i]-travel+1.0f;
        if(!notebook_taken[i] && z>0.6f && z<42.0f)
            DrawNotebook(notebook_x[i],z,i);
    }
    for(i=0;i<3;i++) {
        float z=item_world[i]-travel+1.0f;
        if(!item_taken[i] && z>0.6f && z<42.0f) {
            float x=item_x[i]-player_x;
            float bob=sinf((float)frame_counter*0.10f+i)*0.06f;
            Box(x-0.18f,0.02f+bob,z,0.36f,0.48f,0.27f,0xd47b32ff);
            Box(x-0.12f,0.49f+bob,z+0.04f,0.24f,0.055f,0.18f,0xe6d8aaff);
            Box(x-0.10f,0.18f+bob,z-0.02f,0.20f,0.10f,0.025f,0xffdf83ff);
        }
    }
}

static void DrawTeacher(float z)
{
    float x=enemy_x-player_x;
    float arm=sinf((float)frame_counter*0.17f)*0.13f;
    if(teacher_texture_count>0) {
        int frame=(frame_counter/8)%teacher_texture_count;
        DrawTexturedSprite3D(x,-0.90f,z-0.10f,1.45f,2.35f,
                             &teacher_textures[frame],teacher_texture_offsets[frame]);
        return;
    }
    /* Green shirt, thin legs, head and simple expressive face. */
    Box(x-0.36f,-0.12f,z,0.72f,1.18f,0.38f,0x397c46ff);
    Box(x-0.29f,1.02f,z+0.02f,0.58f,0.58f,0.38f,0xd8b58eff);
    Box(x-0.32f,-0.78f,z+0.07f,0.23f,0.67f,0.25f,0x34343aff);
    Box(x+0.09f,-0.78f,z+0.07f,0.23f,0.67f,0.25f,0x34343aff);
    Box(x-0.50f,0.10f+arm,z+0.04f,0.16f,0.82f,0.20f,0xd8b58eff);
    Box(x+0.34f,0.10f-arm,z+0.04f,0.16f,0.82f,0.20f,0xd8b58eff);
    Box(x-0.18f,1.37f,z-0.025f,0.065f,0.075f,0.025f,0x171717ff);
    Box(x+0.10f,1.37f,z-0.025f,0.065f,0.075f,0.025f,0x171717ff);
    Box(x-0.06f,1.15f,z-0.03f,0.12f,0.035f,0.025f,0x8c5547ff);
}

static void DrawStaminaBar(void)
{
    float width=stamina*1.80f;
    if(width<0.0f) width=0.0f;
    if(width>180.0f) width=180.0f;
    Rect2D(18,75,184,12,0x171717dd);
    Rect2D(20,77,width,8,(stamina>25.0f)?0x56c879ff:0xe5a13aff);
}

static void DrawHUD(void)
{
    char buf[24];
    int i;
    tiny3d_Project2D();
    Rect2D(10,10,250,54,0x17202ae8);
    DrawText(20,18,"NOTEBOOKS",2.0f,0xfff2d5ff);
    sprintf(buf,"%d/7",notebooks);
    DrawText(180,20,buf,2.0f,0xffdf79ff);
    Rect2D(620,10,208,54,0x17202ae8);
    DrawText(634,18,"TIME",2.0f,0xfff2d5ff);
    sprintf(buf,"%03d",time_left);
    DrawText(748,18,buf,2.0f,0xffdf79ff);
    DrawText(20,55,"STAMINA",1.0f,0xfff2d5ff);
    DrawStaminaBar();
    Rect2D(630,76,198,12,0x17202ae8);
    {
        float danger=(17.0f-enemy_z)/17.0f;
        if(danger<0.0f) danger=0.0f;
        if(danger>1.0f) danger=1.0f;
        Rect2D(632,78,danger*194.0f,8,0xd94a42ff);
    }
    DrawText(630,55,"TEACHER",1.0f,0xfff2d5ff);
    for(i=0;i<7;i++) {
        u32 c=notebook_taken[i]?0x4cc879ff:0x656a70ff;
        Rect2D(300+(float)i*35.0f,18,24,22,c);
    }
}

static void DrawTitle(void)
{
    int i;
    tiny3d_Project2D();
    if(title_texture_ready) {
        DrawTexturedSprite2D(0,0,848,512,&title_texture,title_texture_offset);
        DrawCentered(424,390,"PRESS START",2.5f,0xfff2d5ff);
        DrawCentered(424,430,"ARROWS MOVE  R1 RUN",1.5f,0xfff2d5ff);
        return;
    }
    Rect2D(0,0,848,512,0x253a37ff);
    for(i=0;i<13;i++)
        Rect2D(0,(float)i*40.0f,848,2.0f,0x334d48ff);
    Rect2D(90,75,668,365,0xe8dfc8ff);
    Rect2D(105,90,638,335,0xd7cfb8ff);
    Rect2D(120,105,608,14,0x3b7950ff);
    DrawCentered(424,145,"BALDI'S BASICS",5.0f,0x26392bff);
    DrawCentered(424,220,"PS3 EDITION",3.0f,0x3a6847ff);
    Rect2D(265,285,318,3,0x8f8066ff);
    DrawCentered(424,310,"PRESS START",2.5f,0x26392bff);
    DrawCentered(424,360,"ARROWS MOVE  R1 RUN",1.5f,0x3c5145ff);
    DrawCentered(424,390,"CIRCLE BACK",1.5f,0x3c5145ff);
    DrawCentered(424,455,"ORIGINAL PS3 HOMEBREW",1.0f,0x34463dff);
}

static void DrawOverlay(const char *title,const char *line1,const char *line2,u32 accent)
{
    tiny3d_Project2D();
    Rect2D(0,0,848,512,0x111820c9);
    Rect2D(120,120,608,270,0xe8dfcaff);
    Rect2D(140,140,568,12,accent);
    DrawCentered(424,185,title,4.0f,0x26392bff);
    DrawCentered(424,265,line1,2.0f,0x26392bff);
    DrawCentered(424,305,line2,1.7f,0x3d5143ff);
    DrawCentered(424,365,"PRESS START",2.0f,0x26392bff);
}

static void DrawGame(void)
{
    MATRIX projection=MatrixProjPerspective(70.0f,
        (Video_aspect==1)?(4.0f/3.0f):(16.0f/9.0f),0.1f,100.0f);
    MATRIX view=MatrixIdentity();
    tiny3d_Project3D();
    tiny3d_SetProjectionMatrix(&projection);
    tiny3d_SetMatrixModelView(&view);
    DrawFloor();
    DrawCeilingAndWalls();
    DrawHallwayProps();
    DrawPickups();
    DrawTeacher(enemy_z);
    DrawHUD();
}

static void UpdateGame(const padData *pad)
{
    int i;
    const float walk=0.055f;
    const float run=0.095f;
    sprinting=(pad->BTN_R1 && stamina>0.5f)?1:0;

    if(pad->BTN_UP) {
        travel+=sprinting?run:walk;
        if(sprinting) stamina-=0.60f;
    }
    if(pad->BTN_DOWN && travel>0.0f) travel-=walk;
    if(pad->BTN_LEFT && player_x>-2.25f) player_x-=walk;
    if(pad->BTN_RIGHT && player_x<2.25f) player_x+=walk;
    if(!sprinting && stamina<100.0f) stamina+=0.18f;
    if(stamina>100.0f) stamina=100.0f;
    if(stamina<0.0f) stamina=0.0f;

    /* The teacher tracks the player's lane and speeds up as notebooks are found. */
    if(enemy_x<player_x-0.02f) enemy_x+=0.012f;
    if(enemy_x>player_x+0.02f) enemy_x-=0.012f;
    enemy_z-=0.0020f+(float)notebooks*0.00042f;
    if(sprinting) enemy_z+=0.0032f;
    if(enemy_z>22.0f) enemy_z=22.0f;

    for(i=0;i<7;i++) {
        float relz=notebook_world[i]-travel+1.0f;
        if(!notebook_taken[i] && fabsf(relz-0.85f)<0.48f &&
           fabsf(player_x-notebook_x[i])<0.72f) {
            notebook_taken[i]=1;
            notebooks++;
        }
    }
    for(i=0;i<3;i++) {
        float relz=item_world[i]-travel+1.0f;
        if(!item_taken[i] && fabsf(relz-0.85f)<0.55f &&
           fabsf(player_x-item_x[i])<0.75f) {
            item_taken[i]=1;
            stamina+=35.0f;
            if(stamina>100.0f) stamina=100.0f;
        }
    }

    frame_counter++;
    second_counter++;
    if(second_counter>=60) {
        second_counter=0;
        if(time_left>0) time_left--;
    }
    if(enemy_z<1.35f && fabsf(enemy_x-player_x)<0.90f) screen=SCREEN_LOST;
    if(notebooks>=7) screen=SCREEN_WIN;
    if(time_left<=0 && notebooks<7) screen=SCREEN_LOST;
}

int main(void)
{
    padInfo padinfo;
    padData paddata;
    int old_start=0,old_circle=0;
    memset(&padinfo,0,sizeof(padinfo));
    memset(&paddata,0,sizeof(paddata));
    ioPadInit(7);
    tiny3d_Init(2*1024*1024);
    LoadOptionalGameTextures();

    while(1) {
        int start_now,circle_now;
        sysUtilCheckCallback();
        ioPadGetInfo(&padinfo);
        if(padinfo.status[0]) ioPadGetData(0,&paddata);
        else memset(&paddata,0,sizeof(paddata));

        start_now=(paddata.BTN_START!=0);
        circle_now=(paddata.BTN_CIRCLE!=0);
        if(start_now && !old_start) {
            if(screen==SCREEN_TITLE || screen==SCREEN_LOST || screen==SCREEN_WIN)
                ResetGame();
            else if(screen==SCREEN_GAME) screen=SCREEN_PAUSE;
            else if(screen==SCREEN_PAUSE) screen=SCREEN_GAME;
        }
        if(circle_now && !old_circle && screen==SCREEN_GAME)
            screen=SCREEN_TITLE;
        old_start=start_now;
        old_circle=circle_now;

        if(screen==SCREEN_GAME) UpdateGame(&paddata);

        tiny3d_Clear(0xffb8c4c8,TINY3D_CLEAR_ALL);
        tiny3d_AlphaTest(1,0x10,TINY3D_ALPHA_FUNC_GEQUAL);
        tiny3d_BlendFunc(1,
            TINY3D_BLEND_FUNC_SRC_RGB_SRC_ALPHA | TINY3D_BLEND_FUNC_SRC_ALPHA_SRC_ALPHA,
            TINY3D_BLEND_FUNC_DST_RGB_ONE_MINUS_SRC_ALPHA | TINY3D_BLEND_FUNC_DST_ALPHA_ZERO,
            TINY3D_BLEND_RGB_FUNC_ADD | TINY3D_BLEND_ALPHA_FUNC_ADD);
        if(screen==SCREEN_TITLE) DrawTitle();
        else if(screen==SCREEN_GAME) DrawGame();
        else if(screen==SCREEN_PAUSE)
            DrawOverlay("PAUSED","PRESS START TO RESUME","CIRCLE RETURNS TO MENU",0xd49b45ff);
        else if(screen==SCREEN_LOST)
            DrawOverlay("CAUGHT!","THE TEACHER FOUND YOU","TRY AGAIN AND COLLECT 7",0xb94c42ff);
        else
            DrawOverlay("YOU WIN!","ALL 7 NOTEBOOKS FOUND","NICE WORK, STUDENT",0x4b9a63ff);
        tiny3d_Flip();
    }
    ioPadEnd();
    tiny3d_Exit();
    return 0;
}
