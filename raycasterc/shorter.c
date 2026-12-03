#include <raylib.h>
#include <raymath.h>
#include <stdlib.h>
#define WIDTH 320
#define HEIGHT 200
#define TEXSIZE 64

typedef struct {
   float x, y;
   int texture, idx;
   float distance;
} Sprite;

int comp(const void *a, const void *b) {
   return (((Sprite*)a)->distance < ((Sprite*)b)->distance) - (((Sprite*)a)->distance > ((Sprite*)b)->distance);
}

int main() {
   InitWindow(WIDTH * 4, HEIGHT * 4, "Raycaster");
   SetTargetFPS(60);
   DisableCursor();

   int map[24][24] = {{8,8,8,8,8,8,8,8,8,8,8,4,4,6,4,4,6,4,6,4,4,4,6,4}, {8,0,0,0,0,0,0,0,0,0,8,4,0,0,0,0,0,0,0,0,0,0,0,4}, {8,0,3,3,0,0,0,0,0,8,8,4,0,0,0,0,0,0,0,0,0,0,0,6}, {8,0,0,3,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,6}, {8,0,3,3,0,0,0,0,0,8,8,4,0,0,0,0,0,0,0,0,0,0,0,4}, {8,0,0,0,0,0,0,0,0,0,8,4,0,0,0,0,0,6,6,6,0,6,4,6}, {8,8,8,8,0,8,8,8,8,8,8,4,4,4,4,4,4,6,0,0,0,0,0,6}, {7,7,7,7,0,7,7,7,7,0,8,0,8,0,8,0,8,4,0,4,0,6,0,6}, {7,7,0,0,0,0,0,0,7,8,0,8,0,8,0,8,8,6,0,0,0,0,0,6}, {7,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,8,6,0,0,0,0,0,4}, {7,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,8,6,0,6,0,6,0,6}, {7,7,0,0,0,0,0,0,7,8,0,8,0,8,0,8,8,6,4,6,0,6,6,6}, {7,7,7,7,0,7,7,7,7,8,8,4,0,6,8,4,8,3,3,3,0,3,3,3}, {2,2,2,2,0,2,2,2,2,4,6,4,0,0,6,0,6,3,0,0,0,0,0,3}, {2,2,0,0,0,0,0,2,2,4,0,0,0,0,0,0,4,3,0,0,0,0,0,3}, {2,0,0,0,0,0,0,0,2,4,0,0,0,0,0,0,4,3,0,0,0,0,0,3}, {1,0,0,0,0,0,0,0,1,4,4,4,4,4,6,0,6,3,3,0,0,0,3,3}, {2,0,0,0,0,0,0,0,2,2,2,1,2,2,2,6,6,0,0,5,0,5,0,5}, {2,2,0,0,0,0,0,2,2,2,0,0,0,2,2,0,5,0,5,0,0,0,5,5}, {2,0,0,0,0,0,0,0,2,0,0,0,0,0,2,5,0,5,0,5,0,5,0,5}, {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,5}, {2,0,0,0,0,0,0,0,2,0,0,0,0,0,2,5,0,5,0,5,0,5,0,5}, {2,2,0,0,0,0,0,2,2,2,0,0,0,2,2,0,5,0,5,0,0,0,5,5}, {2,2,2,2,1,2,2,2,2,2,2,1,2,2,2,5,5,5,5,5,5,5,5,5}};
   Sprite sprites[] = {{20.5, 11.5, 10}, {18.5,4.5, 10}, {10.0,4.5, 10}, {10.0,12.5,10}, {3.5, 6.5, 10}, {3.5, 20.5,10}, {3.5, 14.5,10}, {14.5,20.5,10}, {18.5, 10.5, 9}, {18.5, 11.5, 9}, {18.5, 12.5, 9}, {21.5, 1.5, 8}, {15.5, 1.5, 8}, {16.0, 1.8, 8}, {16.2, 1.2, 8}, {3.5,  2.5, 8}, {9.5, 15.5, 8}, {10.0, 15.1,8}, {10.5, 15.8,8}};
   Image tex[] = {LoadImage("assets/eagle.png"),LoadImage("assets/bricks.png"),LoadImage("assets/purplestone.png"),LoadImage("assets/graystone.png"),LoadImage("assets/bluestone.png"),LoadImage("assets/mossystone.png"),LoadImage("assets/planks.png"),LoadImage("assets/cobblestone.png"),LoadImage("assets/barrel.png"),LoadImage("assets/pillar.png"),LoadImage("assets/lamp.png"),};
   Image c = GenImageColor(HEIGHT, WIDTH, BLACK);
   Texture ctex = LoadTextureFromImage(c);
   Vector2 player = {22.0f, 11.5f}, dir = {-1.0f, 0.0f}, plane = {0.0f, 0.7f};
   float zbuffer[WIDTH];

   while (!WindowShouldClose()) {
      Vector2 target = Vector2Scale(dir, (IsKeyDown(KEY_W) - IsKeyDown(KEY_S)) * 5.0f * GetFrameTime());
      if (!map[(int)(player.x + target.x)][(int)player.y]) player.x += target.x;
      if (!map[(int)player.x][(int)(player.y + target.y)]) player.y += target.y;
      dir = Vector2Rotate(dir, (IsKeyDown(KEY_A) - IsKeyDown(KEY_D)) * 3.0f * GetFrameTime());
      plane = Vector2Rotate(plane, (IsKeyDown(KEY_A) - IsKeyDown(KEY_D)) * 3.0f * GetFrameTime());

      for (int y = 0; y < HEIGHT; ++y) {
         float rdist = HEIGHT/2.0f / (y > HEIGHT/2.0f ? y - HEIGHT/2.0f : HEIGHT/2.0f - y);
         float stepx = rdist * ((dir.x + plane.x) - (dir.x - plane.x)) / WIDTH;
         float stepy = rdist * ((dir.y + plane.y) - (dir.y - plane.y)) / WIDTH;
         float fx = player.x + rdist * (dir.x - plane.x), fy = player.y + rdist * (dir.y - plane.y);
         for (int x = 0; x < WIDTH; x++, fx += stepx, fy += stepy) {
            int idx = TEXSIZE * ((int)(TEXSIZE * (fx - floorf(fx))) & (TEXSIZE - 1)) + ((int)(TEXSIZE * (fy - floorf(fy))) & (TEXSIZE - 1));
            Color d = ((Color*)(y > HEIGHT/2.0f ? tex[3].data : tex[6].data))[idx];
            ((Color*)c.data)[x * HEIGHT + y] = (Color){d.r >> 1, d.g >> 1, d.b >> 1, d.a};
         }
      }

      for (int x = 0; x < WIDTH; ++x) {
         float rdirx = dir.x + plane.x * (x * 2.0f / WIDTH - 1.0f);
         float rdiry = dir.y + plane.y * (x * 2.0f / WIDTH - 1.0f);
         float dx = (rdirx == 0.0f ? INFINITY : fabsf(1.0f / rdirx));
         float dy = (rdiry == 0.0f ? INFINITY : fabsf(1.0f / rdiry));
         int stepx = (rdirx < 0.0f ? -1 : 1), stepy = (rdiry < 0.0f ? -1 : 1), side, mapx = player.x, mapy = player.y;
         float distx = (rdirx < 0.0f ? player.x - mapx : mapx + 1.0f - player.x) * dx;
         float disty = (rdiry < 0.0f ? player.y - mapy : mapy + 1.0f - player.y) * dy;

         do {(distx < disty
            ? (distx += dx, mapx += stepx, side = 0)
            : (disty += dy, mapy += stepy, side = 1));
         } while (map[mapx][mapy] == 0);

         float distw = (side == 0 ? distx - dx : disty - dy);
         float wallx = (side == 0 ? player.y + distw * rdiry : player.x + distw * rdirx);
         int lineh = HEIGHT / distw, start = fmaxf(-lineh * 0.5f + HEIGHT/2.0f, 0.0f), end = fminf(lineh * 0.5f + HEIGHT/2.0f, HEIGHT);
         int tx = ((side == 0 && rdirx > 0.0f) || (side == 1 && rdiry < 0.0f) ? TEXSIZE - (wallx - floorf(wallx)) * TEXSIZE - 1 : (wallx - floorf(wallx)) * TEXSIZE);
         float step = 1.0f * TEXSIZE / lineh, texpos = (start - HEIGHT/2.0f + lineh * 0.5f) * step;
         for (int y = start; y < end; ++y, texpos += step) {
            Color d = ((Color*)tex[map[mapx][mapy] - 1].data)[((int)texpos & (TEXSIZE - 1)) * TEXSIZE + tx];
            ((Color*)c.data)[x * HEIGHT + y] = (side == 1 ? (Color){d.r >> 1, d.g >> 1, d.b >> 1, d.a} : d);
         }
         zbuffer[x] = distw;
      }

      for (int i = 0; i < 19; ++i) sprites[i] = (Sprite){sprites[i].x, sprites[i].y, sprites[i].texture, i, (player.x - sprites[i].x) * (player.x - sprites[i].x) + (player.y - sprites[i].y) * (player.y - sprites[i].y)};
      qsort(sprites, 19, sizeof(Sprite), comp);

      for (int i = 0; i < 19; i++) {
         float inv = 1.0f / (plane.x * dir.y - dir.x * plane.y);
         float tx = inv * (dir.y * (sprites[i].x - player.x) - dir.x * (sprites[i].y - player.y));
         float ty = inv * (-plane.y * (sprites[i].x - player.x) + plane.x * (sprites[i].y - player.y));
         int screenx = WIDTH/2.0f * (1 + tx / ty), size = fabsf(HEIGHT / ty);
         int starty = fmaxf(-size * 0.5f + HEIGHT/2.0f, 0), endy = fminf(size * 0.5f + HEIGHT/2.0f, HEIGHT);
         int startx = fmaxf(-size * 0.5f + screenx, 0), endx = fminf(size * 0.5f + screenx, WIDTH);
         float invsize = TEXSIZE * 1.0f / size;
         int halfscreenx = -size * 0.5f + screenx;
         for (int x = startx; x < endx; ++x) {
            if (ty <= 0 || x < 0 || x >= WIDTH || ty >= zbuffer[x]) continue;
            for (int y = starty; y < endy; ++y) {
               int ty = (y - HEIGHT/2.0f + size * 0.5f) * invsize;
               Color color = ((Color*)tex[sprites[i].texture].data)[TEXSIZE * ty + (int)((x - halfscreenx) * invsize)];
               if (color.a == 255) ((Color*)c.data)[x * HEIGHT + y] = color;
            }
         }
      }
      BeginDrawing();
      UpdateTexture(ctex, c.data);
      DrawTexturePro(ctex, (Rectangle){0, 0, -HEIGHT, WIDTH}, (Rectangle){0, GetScreenHeight(), GetScreenHeight(), GetScreenWidth()}, (Vector2){0, 0}, -90.0f, WHITE);
      EndDrawing();
   }
   for (int i = 0; i < 11; ++i) UnloadImage(tex[i]);
   UnloadTexture(ctex);
   UnloadImage(c);
   CloseWindow();
}
