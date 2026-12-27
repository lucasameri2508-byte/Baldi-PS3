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
#include <audio/audio.h>
#include <pngdec/pngdec.h>
#include <tiny3d.h>
#include <matrix.h>

typedef enum {
    SCREEN_TITLE=0, SCREEN_GAME, SCREEN_QUESTION, SCREEN_ROOM, SCREEN_PAUSE, SCREEN_LOST, SCREEN_WIN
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
static int mistakes=0;
static int map_open=0;
static int pending_notebook=-1;
static int quiz_a=0,quiz_b=0,quiz_answer=0,quiz_selected=0;
static int quiz_options[3]={0,0,0};
static int quiz_operation=0;
static float monitor_x=1.6f;
static float monitor_z=29.0f;
static int monitor_direction=-1;
static float keeper_x=-1.45f;
static float keeper_z=36.0f;
static int active_room=0;
static int paused_screen=SCREEN_GAME;
static float room_x=0.0f;
static float room_depth=0.0f;
static int room_reward_taken[3]={0,0,0};
static int title_message=0;
static int notebook_taken[7]={0,0,0,0,0,0,0};
static int item_taken[3]={0,0,0};
static const float notebook_world[7]={7.0f,15.0f,23.0f,31.0f,39.0f,47.0f,55.0f};
static const float item_world[3]={11.0f,27.0f,43.0f};
static const float notebook_x[7]={-1.45f,1.45f,-1.45f,1.45f,-1.45f,1.45f,0.0f};
static const float item_x[3]={1.45f,-1.45f,1.45f};
static const float room_door_world[3]={9.0f,16.0f,33.0f};
static const float room_door_x[3]={1.75f,-1.75f,1.75f};

/* Optional user-supplied PNGs. Missing files safely fall back to procedural art. */
#define MAX_TEACHER_FRAMES 8
#define MAX_MONITOR_FRAMES 4
#define MAX_KEEPER_FRAMES 4
static pngData teacher_textures[MAX_TEACHER_FRAMES];
static u32 teacher_texture_offsets[MAX_TEACHER_FRAMES];
static int teacher_texture_count=0;
static pngData monitor_textures[MAX_MONITOR_FRAMES];
static u32 monitor_texture_offsets[MAX_MONITOR_FRAMES];
static int monitor_texture_count=0;
static pngData keeper_textures[MAX_KEEPER_FRAMES];
static u32 keeper_texture_offsets[MAX_KEEPER_FRAMES];
static int keeper_texture_count=0;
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

/* Native PSL1GHT audio: short original synthesized effects, no external files. */
static int audio_ready=0;
static u32 audio_port=0;
static u32 audio_write_index=1;
static float *audio_data_start=NULL;
static int audio_effect=0;
static int audio_samples_left=0;
static int audio_samples_total=0;
static float audio_frequency=440.0f;
static float audio_phase=0.0f;
static float music_phase=0.0f;
static unsigned long music_sample_counter=0;

static void AudioTrigger(int effect);

#define SAVE_MAGIC 0x42414C44U
#define SAVE_VERSION 2U
typedef struct {
    u32 magic;
    u32 version;
    float player_x,travel,enemy_x,enemy_z,monitor_x,monitor_z,keeper_x,keeper_z;
    float stamina,room_x,room_depth;
    int notebooks,time_left,mistakes,active_room,in_room;
    int notebook_taken[7];
    int item_taken[3];
    int room_reward_taken[3];
} SaveData;

static int SaveProgress(void)
{
    SaveData data;
    FILE *file;
    int i;
    const char *paths[2]={
        "/dev_hdd0/tmp/BALDI0001.SAV",
        "/dev_hdd0/game/BALDI0001/USRDIR/BALDI0001.SAV"
    };
    memset(&data,0,sizeof(data));
    data.magic=SAVE_MAGIC;
    data.version=SAVE_VERSION;
    data.player_x=player_x; data.travel=travel;
    data.enemy_x=enemy_x; data.enemy_z=enemy_z;
    data.monitor_x=monitor_x; data.monitor_z=monitor_z;
    data.keeper_x=keeper_x; data.keeper_z=keeper_z;
    data.stamina=stamina; data.room_x=room_x; data.room_depth=room_depth;
    data.notebooks=notebooks; data.time_left=time_left; data.mistakes=mistakes;
    data.active_room=active_room; data.in_room=(screen==SCREEN_ROOM)?1:0;
    for(i=0;i<7;i++) data.notebook_taken[i]=notebook_taken[i];
    for(i=0;i<3;i++) {
        data.item_taken[i]=item_taken[i];
        data.room_reward_taken[i]=room_reward_taken[i];
    }
    for(i=0;i<2;i++) {
        file=fopen(paths[i],"wb");
        if(!file) continue;
        if(fwrite(&data,sizeof(data),1,file)==1) {
            fclose(file);
            return 1;
        }
        fclose(file);
    }
    return 0;
}

static int LoadProgress(void)
{
    SaveData data;
    FILE *file=fopen("/dev_hdd0/tmp/BALDI0001.SAV","rb");
    int i,count=0;
    if(!file) file=fopen("/dev_hdd0/game/BALDI0001/USRDIR/BALDI0001.SAV","rb");
    if(!file) { title_message=1; return 0; }
    if(fread(&data,sizeof(data),1,file)!=1) {
        fclose(file); title_message=1; return 0;
    }
    fclose(file);
    if(data.magic!=SAVE_MAGIC || data.version!=SAVE_VERSION ||
       data.travel<0.0f || data.travel>10000.0f ||
       data.stamina<0.0f || data.stamina>100.0f ||
       data.notebooks<0 || data.notebooks>7 ||
       data.time_left<0 || data.time_left>600 ||
       data.mistakes<0 || data.mistakes>3 ||
       data.active_room<0 || data.active_room>2 ||
       data.player_x<-2.5f || data.player_x>2.5f ||
       data.room_depth<0.0f || data.room_depth>22.0f ||
       data.room_x<-2.5f || data.room_x>2.5f) {
        title_message=1;
        return 0;
    }
    player_x=data.player_x; travel=data.travel;
    enemy_x=data.enemy_x; enemy_z=data.enemy_z;
    monitor_x=data.monitor_x; monitor_z=data.monitor_z;
    keeper_x=data.keeper_x; keeper_z=data.keeper_z;
    stamina=data.stamina; room_x=data.room_x; room_depth=data.room_depth;
    notebooks=data.notebooks; time_left=data.time_left; mistakes=data.mistakes;
    active_room=data.active_room;
    for(i=0;i<7;i++) {
        notebook_taken[i]=(data.notebook_taken[i]!=0);
        if(notebook_taken[i]) count++;
    }
    for(i=0;i<3;i++) {
        item_taken[i]=(data.item_taken[i]!=0);
        room_reward_taken[i]=(data.room_reward_taken[i]!=0);
    }
    if(count!=notebooks) notebooks=count;
    map_open=0;
    screen=data.in_room?SCREEN_ROOM:SCREEN_GAME;
    title_message=2;
    AudioTrigger(2);
    return 1;
}

static void AudioTrigger(int effect)
{
    if(!audio_ready) return;
    audio_effect=effect;
    audio_phase=0.0f;
    if(effect==1) { audio_frequency=520.0f; audio_samples_total=7200; }
    else if(effect==2) { audio_frequency=880.0f; audio_samples_total=5200; }
    else if(effect==3) { audio_frequency=190.0f; audio_samples_total=9000; }
    else if(effect==4) { audio_frequency=660.0f; audio_samples_total=4200; }
    else if(effect==5) { audio_frequency=110.0f; audio_samples_total=14000; }
    else { audio_frequency=440.0f; audio_samples_total=3000; }
    audio_samples_left=audio_samples_total;
}

static void AudioStart(void)
{
    audioPortParam params;
    audioPortConfig config;
    int result;

    memset(&params,0,sizeof(params));
    memset(&config,0,sizeof(config));
    if(audioInit()!=0) return;

    params.numChannels=AUDIO_PORT_2CH;
    params.numBlocks=AUDIO_BLOCK_8;
    params.attrib=0;
    params.level=0.72f;
    result=audioPortOpen(&params,&audio_port);
    if(result!=0) { audioQuit(); return; }

    result=audioGetPortConfig(audio_port,&config);
    if(result!=0) {
        audioPortClose(audio_port);
        audioQuit();
        return;
    }

    audio_data_start=(float *)(u64)config.audioDataStart;
    if(!audio_data_start) {
        audioPortClose(audio_port);
        audioQuit();
        return;
    }

    audio_write_index=1;
    if(audioPortStart(audio_port)!=0) {
        audioPortClose(audio_port);
        audioQuit();
        audio_data_start=NULL;
        return;
    }
    audio_ready=1;
}

static void AudioFillBlock(float *buffer)
{
    int i;
    for(i=0;i<AUDIO_BLOCK_SAMPLES;i++) {
        float sample=0.0f;
        if(audio_samples_left>0) {
            float envelope=(float)audio_samples_left/(float)audio_samples_total;
            float frequency=audio_frequency;
            if(audio_effect==2) frequency+=((float)(audio_samples_total-audio_samples_left)*0.035f);
            sample=sinf(audio_phase)*0.15f*envelope;
            audio_phase+=6.28318530718f*frequency/48000.0f;
            if(audio_phase>6.28318530718f) audio_phase-=6.28318530718f;
            audio_samples_left--;
        } else {
            static const float melody[16]={
                261.63f,0.0f,329.63f,392.00f,0.0f,349.23f,329.63f,0.0f,
                293.66f,0.0f,261.63f,220.00f,0.0f,246.94f,261.63f,0.0f
            };
            unsigned long note=(music_sample_counter/6000UL)%16UL;
            float frequency=melody[note];
            if(frequency>0.0f) {
                sample=(sinf(music_phase)+0.22f*sinf(music_phase*2.0f))*0.022f;
                music_phase+=6.28318530718f*frequency/48000.0f;
                if(music_phase>6.28318530718f) music_phase-=6.28318530718f;
            }
            music_sample_counter++;
        }
        buffer[i*2]=sample;
        buffer[i*2+1]=sample;
    }
}

static void AudioPump(void)
{
    int filled;
    audioPortConfig config;
    if(!audio_ready || !audio_data_start) return;
    for(filled=0;filled<AUDIO_BLOCK_8;filled++) {
        u64 current_block;
        if(audioGetPortConfig(audio_port,&config)!=0) break;
        current_block=config.readIndex;
        float *buffer;
        if((u64)audio_write_index==current_block) break;
        buffer=audio_data_start+(2*AUDIO_BLOCK_SAMPLES*audio_write_index);
        AudioFillBlock(buffer);
        audio_write_index=(audio_write_index+1)%AUDIO_BLOCK_8;
    }
}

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

    /* A second, original patrol character has its own four-frame walk cycle. */
    for(i=0;i<MAX_MONITOR_FRAMES;i++) {
        sprintf(path,
            "/dev_hdd0/game/BALDI0001/USRDIR/assets/generated/characters/monitor/monitor_%03d.png",i);
        if(!LoadOptionalTexture(path,&monitor_textures[i],&monitor_texture_offsets[i]))
            break;
        monitor_texture_count++;
    }

    /* The Page Keeper has an original four-frame floating animation. */
    for(i=0;i<MAX_KEEPER_FRAMES;i++) {
        sprintf(path,
            "/dev_hdd0/game/BALDI0001/USRDIR/assets/generated/characters/keeper/keeper_%03d.png",i);
        if(!LoadOptionalTexture(path,&keeper_textures[i],&keeper_texture_offsets[i]))
            break;
        keeper_texture_count++;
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

static void RoomBox(float x,float y,float z,float w,float h,float d,u32 color)
{
    /* Shift room geometry opposite to the player's lateral movement. */
    Box(x-room_x,y,z,w,h,d,color);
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
    time_left=240; frame_counter=0; second_counter=0;
    mistakes=0; map_open=0; pending_notebook=-1;
    AudioTrigger(1);
    quiz_selected=0;
    monitor_x=1.6f; monitor_z=29.0f; monitor_direction=-1;
    keeper_x=-1.45f; keeper_z=36.0f;
    active_room=0; room_x=0.0f; room_depth=0.0f;
    title_message=0;
    for(i=0;i<7;i++) notebook_taken[i]=0;
    for(i=0;i<3;i++) { item_taken[i]=0; room_reward_taken[i]=0; }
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

static void DrawWingProps(void)
{
    int i;
    for(i=0;i<3;i++) {
        float z=9.0f+(float)i*18.0f-travel+1.0f;
        if(z<0.8f || z>42.0f) continue;

        if(i==0) {
            /* Classroom wing: desks, chairs and yellow notice boards. */
            Box(-2.85f,-0.48f,z,0.92f,0.12f,0.78f,0x9b7049ff);
            Box(-2.76f,-0.92f,z+0.08f,0.10f,0.44f,0.10f,0x51483fff);
            Box(-2.18f,-0.92f,z+0.08f,0.10f,0.44f,0.10f,0x51483fff);
            Box(1.95f,-0.48f,z+2.1f,0.92f,0.12f,0.78f,0x9b7049ff);
            Box(2.03f,-0.92f,z+2.18f,0.10f,0.44f,0.10f,0x51483fff);
            Box(2.61f,-0.92f,z+2.18f,0.10f,0.44f,0.10f,0x51483fff);
            Box(-3.72f,1.35f,z+1.2f,0.08f,0.72f,1.35f,0xc7ad58ff);
        } else if(i==1) {
            /* Library wing: bookcases with brightly coloured book spines. */
            Box(-3.50f,-0.88f,z,0.35f,2.20f,2.70f,0x75533fff);
            Box(-3.43f,-0.36f,z+0.08f,0.22f,0.055f,2.52f,0x3f332fff);
            Box(-3.43f,0.34f,z+0.08f,0.22f,0.055f,2.52f,0x3f332fff);
            Box(-3.43f,1.04f,z+0.08f,0.22f,0.055f,2.52f,0x3f332fff);
            Box(-3.43f,-0.30f,z+0.22f,0.12f,0.55f,0.28f,0x9c4d45ff);
            Box(-3.43f,-0.30f,z+0.62f,0.12f,0.55f,0.28f,0x426b8eff);
            Box(-3.43f,0.40f,z+1.12f,0.12f,0.55f,0.26f,0xa98a43ff);
            Box(3.15f,-0.88f,z+3.2f,0.35f,2.20f,2.4f,0x75533fff);
            Box(3.08f,-0.36f,z+3.28f,0.22f,0.055f,2.2f,0x3f332fff);
            Box(3.08f,0.34f,z+3.28f,0.22f,0.055f,2.2f,0x3f332fff);
            Box(3.08f,1.04f,z+3.28f,0.22f,0.055f,2.2f,0x3f332fff);
        } else {
            /* Cafeteria wing: serving counter, trays and tables. */
            Box(-3.40f,-0.20f,z,0.52f,1.25f,3.0f,0x8d654bff);
            Box(-3.32f,1.08f,z+0.08f,0.38f,0.10f,2.84f,0xd3bd8cff);
            Box(-2.30f,-0.58f,z+3.0f,1.20f,0.12f,1.05f,0x66818aff);
            Box(-2.20f,-0.92f,z+3.08f,0.10f,0.36f,0.10f,0x424c50ff);
            Box(-1.32f,-0.92f,z+3.08f,0.10f,0.36f,0.10f,0x424c50ff);
            Box(1.40f,-0.58f,z+1.0f,1.20f,0.12f,1.05f,0x66818aff);
            Box(1.50f,-0.92f,z+1.08f,0.10f,0.36f,0.10f,0x424c50ff);
            Box(2.38f,-0.92f,z+1.08f,0.10f,0.36f,0.10f,0x424c50ff);
        }
    }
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

static void DrawMonitor(float z)
{
    float x=monitor_x-player_x;
    float swing=sinf((float)frame_counter*0.13f)*0.10f;
    if(monitor_texture_count>0) {
        int frame=(frame_counter/10)%monitor_texture_count;
        DrawTexturedSprite3D(x,-0.90f,z-0.08f,1.30f,2.15f,
                             &monitor_textures[frame],monitor_texture_offsets[frame]);
        return;
    }

    /* Original night-watch character: navy uniform, amber vest and cap. */
    Box(x-0.34f,-0.08f,z,0.68f,1.10f,0.36f,0x294765ff);
    Box(x-0.29f,0.98f,z+0.02f,0.58f,0.55f,0.34f,0xd5a77fff);
    Box(x-0.37f,1.42f,z-0.01f,0.74f,0.16f,0.38f,0x26354dff);
    Box(x-0.27f,1.53f,z+0.02f,0.54f,0.12f,0.32f,0x344d6aff);
    Box(x-0.35f,0.12f+ swing,z+0.02f,0.16f,0.72f,0.20f,0xd5a77fff);
    Box(x+0.19f,0.12f- swing,z+0.02f,0.16f,0.72f,0.20f,0xd5a77fff);
    Box(x-0.25f,-0.78f,z+0.07f,0.20f,0.70f,0.24f,0x202d40ff);
    Box(x+0.05f,-0.78f,z+0.07f,0.20f,0.70f,0.24f,0x202d40ff);
    Box(x-0.30f,0.48f,z-0.02f,0.60f,0.28f,0.06f,0xd3a34fff);
    Box(x-0.17f,1.20f,z-0.025f,0.06f,0.07f,0.025f,0x111820ff);
    Box(x+0.10f,1.20f,z-0.025f,0.06f,0.07f,0.025f,0x111820ff);
}

static void DrawPageKeeper(float z)
{
    float x=keeper_x-player_x;
    float y=0.15f+sinf((float)frame_counter*0.075f)*0.16f;
    if(keeper_texture_count>0) {
        int frame=(frame_counter/12)%keeper_texture_count;
        DrawTexturedSprite3D(x,y,z-0.06f,1.18f,1.75f,
                             &keeper_textures[frame],keeper_texture_offsets[frame]);
        return;
    }
    Box(x-0.33f,y+0.35f,z,0.66f,0.92f,0.30f,0xdfe6dcff);
    Box(x-0.27f,y+1.05f,z+0.01f,0.54f,0.30f,0.28f,0xb4c9d8ff);
    Box(x-0.17f,y+1.19f,z-0.025f,0.07f,0.08f,0.025f,0x111820ff);
    Box(x+0.08f,y+1.19f,z-0.025f,0.07f,0.08f,0.025f,0x111820ff);
    Box(x-0.42f,y+0.52f,z+0.04f,0.12f,0.52f,0.18f,0xe8e7d8ff);
    Box(x+0.30f,y+0.52f,z+0.04f,0.12f,0.52f,0.18f,0xe8e7d8ff);
    Box(x-0.13f,y+0.05f,z+0.06f,0.26f,0.09f,0.12f,0x8b5962ff);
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
    DrawText(630,55,"MR CHALK",1.0f,0xfff2d5ff);
    DrawText(300,55,"ERRORS",1.0f,0xfff2d5ff);
    sprintf(buf,"%d/3",mistakes);
    DrawText(355,55,buf,1.0f,0xffdf79ff);
    for(i=0;i<7;i++) {
        u32 c=notebook_taken[i]?0x4cc879ff:0x656a70ff;
        Rect2D(300+(float)i*35.0f,18,24,22,c);
    }
    for(i=0;i<3;i++) {
        float door_z=room_door_world[i]-travel+1.0f;
        if(fabsf(door_z-0.90f)<1.0f &&
           fabsf(player_x-room_door_x[i])<1.0f) {
            DrawText(20,104,"CROSS ENTER ROOM",1.2f,0xffdf79ff);
            break;
        }
    }
}

static void DrawTitle(void)
{
    int i;
    tiny3d_Project2D();
    if(title_texture_ready) {
        DrawTexturedSprite2D(0,0,848,512,&title_texture,title_texture_offset);
        DrawCentered(424,366,"START NEW GAME",2.0f,0xfff2d5ff);
        DrawCentered(424,400,"SELECT LOAD SAVE",1.6f,0xfff2d5ff);
        if(title_message==1) DrawCentered(424,438,"NO SAVE FOUND",1.0f,0xffb9a3ff);
        else if(title_message==2) DrawCentered(424,438,"SAVE LOADED",1.0f,0xd8ffdfff);
        DrawCentered(424,470,"ARROWS MOVE  R1 RUN",1.0f,0xfff2d5ff);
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
    DrawCentered(424,350,"ARROWS MOVE  R1 RUN",1.35f,0x3c5145ff);
    DrawCentered(424,378,"TRIANGLE MAP",1.35f,0x3c5145ff);
    DrawCentered(424,402,"START NEW GAME",1.4f,0x3c5145ff);
    DrawCentered(424,430,"SELECT LOAD SAVE",1.4f,0x3c5145ff);
    if(title_message==1) DrawCentered(424,468,"NO SAVE FOUND",1.0f,0xb94c42ff);
    else if(title_message==2) DrawCentered(424,468,"SAVE LOADED",1.0f,0x2f7951ff);
    else DrawCentered(424,468,"CIRCLE BACK",1.0f,0x34463dff);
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

static void DrawMapOverlay(void)
{
    int i;
    tiny3d_Project2D();
    Rect2D(220,105,408,300,0x101820ed);
    Rect2D(230,115,388,280,0xd8d1bdff);
    DrawCentered(424,128,"SCHOOL MAP",2.0f,0x253b43ff);
    Rect2D(401,165,46,205,0x8b8d86ff);
    Rect2D(405,170,38,195,0xd0c8b4ff);
    for(i=0;i<3;i++) {
        float y=185.0f+(float)i*58.0f;
        Rect2D(330,y,71,35,(i==0)?0x9b7049ff:((i==1)?0x75533fff:0x66818aff));
        Rect2D(447,y,71,35,(i==0)?0x9b7049ff:((i==1)?0x75533fff:0x66818aff));
    }
    Rect2D(420.0f,340.0f,8,14,0x2f7d51ff);
    Rect2D(414.0f,335.0f,20,8,0x2f7d51ff);
    DrawCentered(424,375,"TRIANGLE CLOSES MAP",1.1f,0x26392bff);
}

static void DrawQuestion(void)
{
    char buf[48];
    int i;
    tiny3d_Project2D();
    Rect2D(0,0,848,512,0x101820ed);
    Rect2D(105,82,638,348,0xe8dfcaff);
    Rect2D(125,102,598,12,0x3f7951ff);
    DrawCentered(424,137,"CLASSROOM QUESTION",3.0f,0x26392bff);

    if(quiz_operation==0)
        sprintf(buf,"%d PLUS %d = ?",quiz_a,quiz_b);
    else if(quiz_operation==1)
        sprintf(buf,"%d MINUS %d = ?",quiz_a,quiz_b);
    else
        sprintf(buf,"%d TIMES %d = ?",quiz_a,quiz_b);
    DrawCentered(424,205,buf,3.0f,0x26392bff);

    for(i=0;i<3;i++) {
        sprintf(buf,"%c: %d",'A'+i,quiz_options[i]);
        Rect2D(245,258.0f+(float)i*31.0f,358,25,
               (i==quiz_selected)?0x6e9b75ff:0xc4bba5ff);
        DrawCentered(424,262.0f+(float)i*31.0f,buf,1.7f,0x18252aff);
    }
    DrawCentered(424,360,"LEFT RIGHT SELECT",1.3f,0x26392bff);
    DrawCentered(424,390,"CROSS CONFIRM",1.5f,0x26392bff);
    DrawCentered(424,420,"THREE ERRORS AND THE GAME ENDS",1.0f,0x68443aff);
}

static void BeginQuestion(int index)
{
    int i,correct,correct_slot=index%3;
    quiz_operation=index%3;
    if(quiz_operation==0) {
        quiz_a=3+(index*2)%8;
        quiz_b=2+(index*3)%7;
        correct=quiz_a+quiz_b;
    } else if(quiz_operation==1) {
        quiz_b=2+(index*2)%6;
        quiz_a=quiz_b+3+(index%5);
        correct=quiz_a-quiz_b;
    } else {
        quiz_a=2+(index%5);
        quiz_b=2+((index*3)%4);
        correct=quiz_a*quiz_b;
    }
    quiz_answer=correct;
    for(i=0;i<3;i++) {
        if(i==correct_slot) quiz_options[i]=correct;
        else if(i==(correct_slot+1)%3) quiz_options[i]=correct+2+(index%2);
        else quiz_options[i]=(correct>1)?correct-1:correct+1;
    }
    quiz_selected=0;
    pending_notebook=index;
    screen=SCREEN_QUESTION;
}

static void UpdateQuestion(int confirm_pressed,int left_pressed,int right_pressed)
{
    if(left_pressed) quiz_selected=(quiz_selected+2)%3;
    if(right_pressed) quiz_selected=(quiz_selected+1)%3;

    if(confirm_pressed) {
        if(quiz_options[quiz_selected]==quiz_answer) {
            if(pending_notebook>=0 && pending_notebook<7 && !notebook_taken[pending_notebook]) {
                notebook_taken[pending_notebook]=1;
                notebooks++;
            }
            pending_notebook=-1;
            AudioTrigger(2);
            screen=SCREEN_GAME;
            SaveProgress();
        } else {
            mistakes++;
            AudioTrigger(3);
            enemy_z-=1.65f;
            monitor_z-=1.2f;
            pending_notebook=-1;
            screen=(mistakes>=3)?SCREEN_LOST:SCREEN_GAME;
            SaveProgress();
        }
    }
}

static void DrawRoom(void)
{
    MATRIX projection=MatrixProjPerspective(70.0f,
        (Video_aspect==1)?(4.0f/3.0f):(16.0f/9.0f),0.1f,100.0f);
    MATRIX view=MatrixIdentity();
    int i;
    float target_z=11.0f-room_depth;
    tiny3d_Project3D();
    tiny3d_SetProjectionMatrix(&projection);
    tiny3d_SetMatrixModelView(&view);

    Quad(-4,-1,0.2f,-4,-1,24,4,-1,24,4,-1,0.2f,0xb5ae9cff);
    Quad(-4,3,0.2f,4,3,0.2f,4,3,24,-4,3,24,0xd9d4c6ff);
    Quad(-4,-1,0.2f,-4,3,0.2f,-4,3,24,-4,-1,24,0xc6c0afff);
    Quad(4,-1,0.2f,4,-1,24,4,3,24,4,3,0.2f,0xc6c0afff);
    Quad(-4,-1,24,-4,3,24,4,3,24,4,-1,24,0xd2cbb8ff);

    for(i=0;i<10;i++) {
        float z=2.0f+(float)i*2.2f-room_depth;
        if(z>0.2f && z<24.0f) {
            RoomBox(-3.98f,-0.94f,z,0.06f,0.52f,0.07f,0x8d846fff);
            RoomBox(3.92f,-0.94f,z,0.06f,0.52f,0.07f,0x8d846fff);
        }
    }

    if(active_room==0) {
        RoomBox(-1.5f,1.2f,19.7f-room_depth,3.0f,1.05f,0.12f,0x355e49ff);
        RoomBox(-0.16f,1.55f,19.5f-room_depth,0.32f,0.32f,0.08f,0xe8dfc8ff);
        for(i=0;i<4;i++) {
            float z=4.0f+(float)i*3.8f-room_depth;
            RoomBox(-2.7f,-0.45f,z,1.1f,0.12f,0.72f,0x9b7049ff);
            RoomBox(-2.58f,-0.92f,z+0.08f,0.10f,0.47f,0.10f,0x51483fff);
            RoomBox(-1.72f,-0.92f,z+0.08f,0.10f,0.47f,0.10f,0x51483fff);
            RoomBox(1.4f,-0.45f,z+1.65f,1.1f,0.12f,0.72f,0x9b7049ff);
            RoomBox(1.52f,-0.92f,z+1.73f,0.10f,0.47f,0.10f,0x51483fff);
            RoomBox(2.38f,-0.92f,z+1.73f,0.10f,0.47f,0.10f,0x51483fff);
        }
    } else if(active_room==1) {
        for(i=0;i<4;i++) {
            float z=3.0f+(float)i*4.8f-room_depth;
            RoomBox(-3.55f,-0.9f,z,0.42f,2.35f,2.6f,0x75533fff);
            RoomBox(-3.47f,-0.25f,z+0.08f,0.24f,0.06f,2.45f,0x3f332fff);
            RoomBox(-3.47f,0.48f,z+0.08f,0.24f,0.06f,2.45f,0x3f332fff);
            RoomBox(-3.47f,1.14f,z+0.08f,0.24f,0.06f,2.45f,0x3f332fff);
            RoomBox(-3.47f,-0.18f,z+0.22f,0.12f,0.50f,0.25f,0x9c4d45ff);
            RoomBox(-3.47f,-0.18f,z+0.60f,0.12f,0.50f,0.25f,0x426b8eff);
            RoomBox(-3.47f,0.55f,z+1.08f,0.12f,0.50f,0.25f,0xa98a43ff);
            RoomBox(3.08f,-0.9f,z+1.2f,0.42f,2.35f,2.6f,0x75533fff);
            RoomBox(3.00f,-0.25f,z+1.28f,0.24f,0.06f,2.45f,0x3f332fff);
            RoomBox(3.00f,0.48f,z+1.28f,0.24f,0.06f,2.45f,0x3f332fff);
        }
    } else {
        RoomBox(-3.45f,-0.22f,5.0f-room_depth,0.52f,1.30f,7.0f,0x8d654bff);
        RoomBox(-3.36f,1.12f,5.1f-room_depth,0.36f,0.12f,6.8f,0xd3bd8cff);
        for(i=0;i<3;i++) {
            float z=4.0f+(float)i*5.0f-room_depth;
            RoomBox(-1.75f,-0.52f,z,1.35f,0.12f,1.0f,0x66818aff);
            RoomBox(-1.62f,-0.92f,z+0.08f,0.12f,0.37f,0.12f,0x424c50ff);
            RoomBox(-0.63f,-0.92f,z+0.08f,0.12f,0.37f,0.12f,0x424c50ff);
            RoomBox(1.25f,-0.52f,z+2.1f,1.35f,0.12f,1.0f,0x66818aff);
            RoomBox(1.38f,-0.92f,z+2.18f,0.12f,0.37f,0.12f,0x424c50ff);
        }
    }

    if(!room_reward_taken[active_room] && target_z>0.6f && target_z<23.0f) {
        u32 reward_color=(active_room==0)?0x65a5bfff:((active_room==1)?0xc3a44cff:0x64a66cff);
        RoomBox(-0.28f,0.05f,target_z,0.56f,0.64f,0.24f,reward_color);
        RoomBox(-0.18f,0.71f,target_z+0.02f,0.36f,0.08f,0.18f,0xe8dfc8ff);
    }

    tiny3d_Project2D();
    Rect2D(12,10,824,54,0x17202ae8);
    if(active_room==0) DrawText(26,22,"CLASSROOM",2.0f,0xfff2d5ff);
    else if(active_room==1) DrawText(26,22,"LIBRARY",2.0f,0xfff2d5ff);
    else DrawText(26,22,"CAFETERIA",2.0f,0xfff2d5ff);
    DrawText(520,22,"CIRCLE EXIT",1.5f,0xffdf79ff);
    if(!room_reward_taken[active_room] && target_z>0.6f && target_z<23.0f)
        DrawCentered(424,390,"CROSS COLLECT ROOM BONUS",1.5f,0xfff2d5ff);
    else
        DrawCentered(424,390,"EXPLORE WITH ARROWS - CIRCLE TO EXIT",1.25f,0xfff2d5ff);
}

static void UpdateRoom(const padData *pad,int cross_pressed)
{
    if(pad->BTN_UP && room_depth<20.0f) room_depth+=0.055f;
    if(pad->BTN_DOWN && room_depth>0.0f) room_depth-=0.055f;
    if(pad->BTN_LEFT && room_x>-2.4f) room_x-=0.055f;
    if(pad->BTN_RIGHT && room_x<2.4f) room_x+=0.055f;

    if(cross_pressed && !room_reward_taken[active_room] &&
       fabsf(room_depth-11.0f)<1.1f && fabsf(room_x)<1.35f) {
        room_reward_taken[active_room]=1;
        if(active_room==0) {
            if(mistakes>0) mistakes--;
            else time_left+=20;
        } else if(active_room==1) {
            time_left+=45;
            if(time_left>360) time_left=360;
        } else {
            stamina=100.0f;
        }
        AudioTrigger(4);
        SaveProgress();
    }

    frame_counter++;
    second_counter++;
    if(second_counter>=60) {
        second_counter=0;
        if(time_left>0) time_left--;
    }
    if(time_left<=0 && notebooks<7) {
        screen=SCREEN_LOST;
        AudioTrigger(5);
    }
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
    DrawWingProps();
    DrawPickups();
    DrawTeacher(enemy_z);
    DrawMonitor(monitor_z);
    DrawPageKeeper(keeper_z);
    DrawHUD();
    if(map_open) DrawMapOverlay();
}

static void UpdateGame(const padData *pad,int cross_pressed,int triangle_pressed)
{
    int i;
    if(triangle_pressed) map_open=!map_open;
    if(map_open) return;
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

    /* Mr Chalk follows the player's lane. The night watch patrol crosses lanes. */
    if(enemy_x<player_x-0.02f) enemy_x+=0.012f;
    if(enemy_x>player_x+0.02f) enemy_x-=0.012f;
    enemy_z-=0.0020f+(float)notebooks*0.00042f;
    if(sprinting) enemy_z+=0.0032f;
    if(enemy_z>22.0f) enemy_z=22.0f;

    monitor_x+=(float)monitor_direction*0.010f;
    if(monitor_x>1.85f) { monitor_x=1.85f; monitor_direction=-1; }
    if(monitor_x<-1.85f) { monitor_x=-1.85f; monitor_direction=1; }
    monitor_z-=0.0011f+(float)notebooks*0.00022f;
    if(sprinting) monitor_z+=0.0019f;
    if(monitor_z>34.0f) monitor_z=34.0f;

    if(sprinting) {
        keeper_z-=0.0042f;
        if(keeper_x<player_x-0.02f) keeper_x+=0.009f;
        if(keeper_x>player_x+0.02f) keeper_x-=0.009f;
    } else {
        keeper_z+=0.0014f;
        keeper_x+=sinf((float)frame_counter*0.025f)*0.003f;
    }
    if(keeper_z>42.0f) keeper_z=42.0f;

    for(i=0;i<3;i++) {
        float door_z=room_door_world[i]-travel+1.0f;
        if(fabsf(door_z-0.90f)<0.70f &&
           fabsf(player_x-room_door_x[i])<0.82f && cross_pressed) {
            active_room=i;
            room_x=0.0f;
            room_depth=0.0f;
            screen=SCREEN_ROOM;
            map_open=0;
            SaveProgress();
            return;
        }
    }

    for(i=0;i<7;i++) {
        float relz=notebook_world[i]-travel+1.0f;
        if(!notebook_taken[i] && fabsf(relz-0.85f)<0.48f &&
           fabsf(player_x-notebook_x[i])<0.72f) {
            BeginQuestion(i);
            break;
        }
    }
    for(i=0;i<3;i++) {
        float relz=item_world[i]-travel+1.0f;
        if(!item_taken[i] && fabsf(relz-0.85f)<0.55f &&
           fabsf(player_x-item_x[i])<0.75f) {
            item_taken[i]=1;
            AudioTrigger(4);
            if(i==0) {
                stamina+=35.0f;             /* energy drink */
                if(stamina>100.0f) stamina=100.0f;
            } else if(i==1) {
                enemy_z+=1.6f;               /* noise-cancelling ear defenders */
                monitor_z+=1.2f;
                if(enemy_z>22.0f) enemy_z=22.0f;
                if(monitor_z>34.0f) monitor_z=34.0f;
            } else {
                time_left+=25;               /* spare clock battery */
                if(time_left>300) time_left=300;
            }
            SaveProgress();
        }
    }

    frame_counter++;
    second_counter++;
    if(second_counter>=60) {
        second_counter=0;
        if(time_left>0) time_left--;
    }
    if((enemy_z<1.35f && fabsf(enemy_x-player_x)<0.90f) ||
       (monitor_z<1.25f && fabsf(monitor_x-player_x)<0.82f) ||
       (keeper_z<1.35f && fabsf(keeper_x-player_x)<0.88f) ||
       (time_left<=0 && notebooks<7)) {
        if(screen!=SCREEN_LOST) AudioTrigger(5);
        screen=SCREEN_LOST;
        SaveProgress();
    }
    if(notebooks>=7 && screen!=SCREEN_WIN) {
        AudioTrigger(2);
        screen=SCREEN_WIN;
        SaveProgress();
    }
}

int main(void)
{
    padInfo padinfo;
    padData paddata;
    int old_start=0,old_circle=0,old_cross=0,old_triangle=0;
    int old_select=0,old_left=0,old_right=0;
    memset(&padinfo,0,sizeof(padinfo));
    memset(&paddata,0,sizeof(paddata));
    ioPadInit(7);
    tiny3d_Init(2*1024*1024);
    AudioStart();
    LoadOptionalGameTextures();

    while(1) {
        int start_now,circle_now,cross_now,triangle_now,select_now;
        int cross_pressed,circle_pressed,triangle_pressed,select_pressed;
        int left_pressed,right_pressed;
        sysUtilCheckCallback();
        ioPadGetInfo(&padinfo);
        if(padinfo.status[0]) ioPadGetData(0,&paddata);
        else memset(&paddata,0,sizeof(paddata));

        start_now=(paddata.BTN_START!=0);
        circle_now=(paddata.BTN_CIRCLE!=0);
        cross_now=(paddata.BTN_CROSS!=0);
        triangle_now=(paddata.BTN_TRIANGLE!=0);
        select_now=(paddata.BTN_SELECT!=0);
        cross_pressed=cross_now && !old_cross;
        circle_pressed=circle_now && !old_circle;
        triangle_pressed=triangle_now && !old_triangle;
        select_pressed=select_now && !old_select;
        left_pressed=paddata.BTN_LEFT && !old_left;
        right_pressed=paddata.BTN_RIGHT && !old_right;

        if(screen==SCREEN_TITLE && select_pressed) {
            LoadProgress();
        } else if(start_now && !old_start) {
            if(screen==SCREEN_TITLE || screen==SCREEN_LOST || screen==SCREEN_WIN)
                ResetGame();
            else if(screen==SCREEN_GAME || screen==SCREEN_ROOM) {
                paused_screen=screen;
                SaveProgress();
                screen=SCREEN_PAUSE;
            } else if(screen==SCREEN_PAUSE) {
                screen=paused_screen;
            }
        }

        if(circle_pressed && screen==SCREEN_GAME) {
            SaveProgress();
            screen=SCREEN_TITLE;
            map_open=0;
        } else if(circle_pressed && screen==SCREEN_ROOM) {
            screen=SCREEN_GAME;
            SaveProgress();
        } else if(circle_pressed && screen==SCREEN_PAUSE) {
            SaveProgress();
            screen=SCREEN_TITLE;
        }

        old_start=start_now;
        old_circle=circle_now;
        old_cross=cross_now;
        old_triangle=triangle_now;
        old_select=select_now;
        old_left=paddata.BTN_LEFT;
        old_right=paddata.BTN_RIGHT;

        if(screen==SCREEN_GAME) {
            UpdateGame(&paddata,cross_pressed,triangle_pressed);
        } else if(screen==SCREEN_ROOM) {
            UpdateRoom(&paddata,cross_pressed);
        } else if(screen==SCREEN_QUESTION) {
            UpdateQuestion(cross_pressed,left_pressed,right_pressed);
        }

        tiny3d_Clear(0xffb8c4c8,TINY3D_CLEAR_ALL);
        tiny3d_AlphaTest(1,0x10,TINY3D_ALPHA_FUNC_GEQUAL);
        tiny3d_BlendFunc(1,
            TINY3D_BLEND_FUNC_SRC_RGB_SRC_ALPHA | TINY3D_BLEND_FUNC_SRC_ALPHA_SRC_ALPHA,
            TINY3D_BLEND_FUNC_DST_RGB_ONE_MINUS_SRC_ALPHA | TINY3D_BLEND_FUNC_DST_ALPHA_ZERO,
            TINY3D_BLEND_RGB_FUNC_ADD | TINY3D_BLEND_ALPHA_FUNC_ADD);
        if(screen==SCREEN_TITLE) DrawTitle();
        else if(screen==SCREEN_GAME) DrawGame();
        else if(screen==SCREEN_ROOM) DrawRoom();
        else if(screen==SCREEN_QUESTION) DrawQuestion();
        else if(screen==SCREEN_PAUSE)
            DrawOverlay("PAUSED","PRESS START TO RESUME","CIRCLE SAVES AND RETURNS",0xd49b45ff);
        else if(screen==SCREEN_LOST)
            DrawOverlay("CAUGHT!","THE TEACHER FOUND YOU","TRY AGAIN AND COLLECT 7",0xb94c42ff);
        else
            DrawOverlay("YOU WIN!","ALL 7 NOTEBOOKS FOUND","NICE WORK, STUDENT",0x4b9a63ff);
        AudioPump();
        tiny3d_Flip();
    }
    return 0;
}
