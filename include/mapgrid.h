/*
 * mapgrid.h - tile-map collision, pathfinding and the Cirno chaser.
 *
 * Map bitmap legend (map.png):
 *   white (255,255,255) = outer wall      TILE_SOLID  (full blocks, never walkable)
 *   black (0,0,0)       = hallway         TILE_HALL
 *   red   (255,0,0)     = classroom edge  TILE_ROOM   (walkable: it is part of the room)
 *   green (0,255,0)     = classroom floor TILE_ROOM
 *   blue  (0,0,255)     = classroom door  TILE_DOOR   (the gap in the wall; the door panel is main.c)
 *
 * Like the real game, walls are thin panels standing on the EDGE between two tiles:
 * between hallway and classroom (except at the door), and against the outer wall.
 * Everything outside the bitmap is solid.
 * World position of tile (x,y) is (mapPos.x + x, mapPos.z + y). Vector2.y holds world Z.
 */
#ifndef MAPGRID_H
#define MAPGRID_H

#include "raylib.h"
#include <math.h>
#include <string.h>

#define MAX_MAP_W 256
#define MAX_MAP_H 256
#define MAX_QUEUE (MAX_MAP_W * MAX_MAP_H)

typedef struct
{
    short x;
    short y;
} BFSNode;

typedef bool (*ExtraBlockFn)(Vector2 pos, float radius, void *user);

static inline int GridClampInt(int v, int lo, int hi)
{
    return v < lo ? lo : (v > hi ? hi : v);
}

typedef enum { TILE_SOLID = 0, TILE_HALL, TILE_ROOM, TILE_DOOR } TileKind;

static inline TileKind TileKindAt(const Color *px, int w, int h, int x, int y)
{
    if (x < 0 || y < 0 || x >= w || y >= h) return TILE_SOLID;

    Color c = px[y * w + x];
    if (c.r == 255 && c.g == 255 && c.b == 255) return TILE_SOLID;
    if (c.r == 0 && c.g == 0 && c.b == 255)     return TILE_DOOR;
    if (c.r == 255 || c.g == 255)               return TILE_ROOM;   /* red edge, green floor */
    return TILE_HALL;
}

static inline bool TileIsSolid(const Color *px, int w, int h, int x, int y)
{
    return TileKindAt(px, w, h, x, y) == TILE_SOLID;
}

/* Is there a wall panel on the edge between two orthogonally adjacent tiles? */
static inline bool EdgeIsWall(TileKind a, TileKind b)
{
    if (a == b) return false;
    if (a == TILE_SOLID || b == TILE_SOLID) return true;
    if (a == TILE_DOOR || b == TILE_DOOR) return false;   /* the door gap */
    return true;                                          /* hall <-> room */
}

/* Can you walk straight from tile (x0,y0) into the orthogonal neighbour (x1,y1)? */
static inline bool StepOpen(const Color *px, int w, int h, int x0, int y0, int x1, int y1)
{
    return !EdgeIsWall(TileKindAt(px, w, h, x0, y0), TileKindAt(px, w, h, x1, y1));
}

#define WALL_THICKNESS 0.06f

static inline int WorldToTile(float world, float origin)
{
    /* floorf, not (int): (int) rounds toward zero and breaks for negative values */
    return (int)floorf(world - origin);
}

/* Circle against the outer-wall blocks and the thin hall/classroom wall panels around it. */
static bool GridCircleBlocked(Vector2 pos, float radius, const Color *px, int w, int h, Vector3 mapPos)
{
    int cx = WorldToTile(pos.x, mapPos.x);
    int cy = WorldToTile(pos.y, mapPos.z);

    for (int y = cy - 1; y <= cy + 1; y++)
    {
        for (int x = cx - 1; x <= cx + 1; x++)
        {
            TileKind k = TileKindAt(px, w, h, x, y);

            if (k == TILE_SOLID)
            {
                Rectangle tile = { mapPos.x + (float)x, mapPos.z + (float)y, 1.0f, 1.0f };
                if (CheckCollisionCircleRec(pos, radius, tile)) return true;
                continue;
            }

            /* panel on the right edge of this tile (line X = x + 1) */
            if (EdgeIsWall(k, TileKindAt(px, w, h, x + 1, y)))
            {
                Rectangle r = { mapPos.x + (float)x + 1.0f - WALL_THICKNESS * 0.5f, mapPos.z + (float)y,
                                WALL_THICKNESS, 1.0f };
                if (CheckCollisionCircleRec(pos, radius, r)) return true;
            }
            /* panel on the bottom edge of this tile (line Z = y + 1) */
            if (EdgeIsWall(k, TileKindAt(px, w, h, x, y + 1)))
            {
                Rectangle r = { mapPos.x + (float)x, mapPos.z + (float)y + 1.0f - WALL_THICKNESS * 0.5f,
                                1.0f, WALL_THICKNESS };
                if (CheckCollisionCircleRec(pos, radius, r)) return true;
            }
            /* top / left edges are the bottom / right edges of the neighbours above / left,
               which this loop covers because it starts one tile before the circle's tile */
        }
    }
    return false;
}

static inline bool GridBlocked(Vector2 pos, float radius, const Color *px, int w, int h,
                               Vector3 mapPos, ExtraBlockFn extra, void *user)
{
    if (GridCircleBlocked(pos, radius, px, w, h, mapPos)) return true;
    return extra && extra(pos, radius, user);
}

/* Move with wall sliding: try the full move, then X only, then Z only. */
static void GridMoveCircle(Vector2 *pos, Vector2 delta, float radius, const Color *px, int w, int h,
                           Vector3 mapPos, ExtraBlockFn extra, void *user)
{
    Vector2 t = { pos->x + delta.x, pos->y + delta.y };
    if (!GridBlocked(t, radius, px, w, h, mapPos, extra, user))
    {
        *pos = t;
        return;
    }

    if (delta.x != 0.0f)
    {
        t = (Vector2){ pos->x + delta.x, pos->y };
        if (!GridBlocked(t, radius, px, w, h, mapPos, extra, user)) *pos = t;
    }
    if (delta.y != 0.0f)
    {
        t = (Vector2){ pos->x, pos->y + delta.y };
        if (!GridBlocked(t, radius, px, w, h, mapPos, extra, user)) *pos = t;
    }
}

/* True when a circle of this radius can travel the straight line a->b without touching a wall. */
static bool GridLineClear(Vector2 a, Vector2 b, float radius, const Color *px, int w, int h, Vector3 mapPos)
{
    float dx = b.x - a.x;
    float dy = b.y - a.y;
    float len = sqrtf(dx * dx + dy * dy);
    int steps = (int)(len / 0.1f) + 1;

    for (int i = 1; i <= steps; i++)
    {
        float t = (float)i / (float)steps;
        Vector2 p = { a.x + dx * t, a.y + dy * t };
        if (GridCircleBlocked(p, radius, px, w, h, mapPos)) return false;
    }
    return true;
}

/* ---------------------------------------------------------------- BFS */

static unsigned short visitStamp[MAX_MAP_H][MAX_MAP_W]; /* stamp trick: no per-search memset */
static unsigned short curStamp = 0;
static short parentX[MAX_MAP_H][MAX_MAP_W];
static short parentY[MAX_MAP_H][MAX_MAP_W];
static BFSNode bfsQueue[MAX_QUEUE];

static bool FindPath(const Color *px, int w, int h, int startX, int startY, int goalX, int goalY)
{
    if (w > MAX_MAP_W || h > MAX_MAP_H) return false;
    if (TileIsSolid(px, w, h, startX, startY) || TileIsSolid(px, w, h, goalX, goalY)) return false;

    if (++curStamp == 0)
    {
        memset(visitStamp, 0, sizeof(visitStamp));
        curStamp = 1;
    }

    int head = 0, tail = 0;
    bfsQueue[tail++] = (BFSNode){ (short)startX, (short)startY };
    visitStamp[startY][startX] = curStamp;
    parentX[startY][startX] = (short)startX;
    parentY[startY][startX] = (short)startY;

    /* straight moves first so ties prefer straight paths */
    static const int dx[8] = { 1, -1, 0, 0, 1, 1, -1, -1 };
    static const int dy[8] = { 0, 0, 1, -1, 1, -1, 1, -1 };

    while (head < tail)
    {
        BFSNode cur = bfsQueue[head++];
        if (cur.x == goalX && cur.y == goalY) return true;

        for (int i = 0; i < 8; i++)
        {
            int nx = cur.x + dx[i];
            int ny = cur.y + dy[i];

            if (TileIsSolid(px, w, h, nx, ny)) continue;
            if (visitStamp[ny][nx] == curStamp) continue;

            if (dx[i] == 0 || dy[i] == 0)
            {
                if (!StepOpen(px, w, h, cur.x, cur.y, nx, ny)) continue;
            }
            else
            {
                /* no cutting corners: both L-shaped routes around the corner must be open */
                if (!StepOpen(px, w, h, cur.x, cur.y, nx, cur.y)) continue;
                if (!StepOpen(px, w, h, nx, cur.y, nx, ny)) continue;
                if (!StepOpen(px, w, h, cur.x, cur.y, cur.x, ny)) continue;
                if (!StepOpen(px, w, h, cur.x, ny, nx, ny)) continue;
            }

            visitStamp[ny][nx] = curStamp;
            parentX[ny][nx] = cur.x;
            parentY[ny][nx] = cur.y;
            bfsQueue[tail++] = (BFSNode){ (short)nx, (short)ny };
        }
    }
    return false;
}

/* Valid only right after FindPath() returned true for the same start/goal. */
static void GetNextTile(int startX, int startY, int goalX, int goalY, int *nextX, int *nextY)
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

/* ------------------------------------------------------------ Chaser */

typedef struct
{
    Vector3 pos;
    int nextX, nextY;                       /* next tile on the path */
    int lastSX, lastSY, lastGX, lastGY;     /* tiles the cached path was computed for */
} Chaser;

static void ChaserReset(Chaser *c, Vector3 start)
{
    c->pos = start;
    c->nextX = c->nextY = -1;
    c->lastSX = c->lastSY = c->lastGX = c->lastGY = -1;
}

/*
 * Straight line to the target when nothing is in the way, otherwise follow the BFS path
 * tile by tile. The path is only recomputed when Cirno or the target changes tile.
 */
static void ChaserUpdate(Chaser *c, Vector2 target, float speed, float radius, float dt,
                         const Color *px, int w, int h, Vector3 mapPos,
                         ExtraBlockFn extra, void *user)
{
    Vector2 from = { c->pos.x, c->pos.z };

    int sx = GridClampInt(WorldToTile(from.x, mapPos.x), 0, w - 1);
    int sy = GridClampInt(WorldToTile(from.y, mapPos.z), 0, h - 1);
    int gx = GridClampInt(WorldToTile(target.x, mapPos.x), 0, w - 1);
    int gy = GridClampInt(WorldToTile(target.y, mapPos.z), 0, h - 1);

    Vector2 goal = target;

    if (!GridLineClear(from, target, radius, px, w, h, mapPos))
    {
        if (sx != c->lastSX || sy != c->lastSY || gx != c->lastGX || gy != c->lastGY)
        {
            c->lastSX = sx; c->lastSY = sy; c->lastGX = gx; c->lastGY = gy;
            c->nextX = sx;
            c->nextY = sy;
            if (FindPath(px, w, h, sx, sy, gx, gy))
                GetNextTile(sx, sy, gx, gy, &c->nextX, &c->nextY);
        }

        if (c->nextX != sx || c->nextY != sy)
        {
            goal.x = mapPos.x + (float)c->nextX + 0.5f;
            goal.y = mapPos.z + (float)c->nextY + 0.5f;
        }
    }

    float dx = goal.x - from.x;
    float dz = goal.y - from.y;
    float dist = sqrtf(dx * dx + dz * dz);
    if (dist < 0.0001f) return;

    float step = speed * dt;
    if (step > dist) step = dist;

    Vector2 d = { dx / dist * step, dz / dist * step };
    GridMoveCircle(&from, d, radius, px, w, h, mapPos, extra, user);

    c->pos.x = from.x;
    c->pos.z = from.y;
}

#endif /* MAPGRID_H */
