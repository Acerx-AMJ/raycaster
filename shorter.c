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
   Image texturemap[] = {LoadImage("assets/eagle.png"),LoadImage("assets/bricks.png"),LoadImage("assets/purplestone.png"),LoadImage("assets/graystone.png"),LoadImage("assets/bluestone.png"),LoadImage("assets/mossystone.png"),LoadImage("assets/planks.png"),LoadImage("assets/cobblestone.png"),LoadImage("assets/barrel.png"),LoadImage("assets/pillar.png"),LoadImage("assets/lamp.png"),};
   Image canvas = GenImageColor(HEIGHT, WIDTH, BLACK);
   Texture canvasTexture = LoadTextureFromImage(canvas);
   Vector2 player = {22.0f, 11.5f}, direction = {-1.0f, 0.0f}, plane = {0.0f, 0.7f};
   float zbuffer[WIDTH];

   while (!WindowShouldClose()) {
      Vector2 target = Vector2Scale(direction, (IsKeyDown(KEY_W) - IsKeyDown(KEY_S)) * 5.0f * GetFrameTime());
      if (!map[(int)(player.x + target.x)][(int)player.y]) player.x += target.x;
      if (!map[(int)player.x][(int)(player.y + target.y)]) player.y += target.y;
      direction = Vector2Rotate(direction, (IsKeyDown(KEY_A) - IsKeyDown(KEY_D)) * 3.0f * GetFrameTime());
      plane = Vector2Rotate(plane, (IsKeyDown(KEY_A) - IsKeyDown(KEY_D)) * 3.0f * GetFrameTime());

      for (int y = 0; y < HEIGHT; ++y) {
         float rowDistance = HEIGHT/2.0f / (y > HEIGHT/2.0f ? y - HEIGHT/2.0f : HEIGHT/2.0f - y);
         float floorStepX = rowDistance * ((direction.x + plane.x) - (direction.x - plane.x)) / WIDTH;
         float floorStepY = rowDistance * ((direction.y + plane.y) - (direction.y - plane.y)) / WIDTH;
         float floorX = player.x + rowDistance * (direction.x - plane.x);
         float floorY = player.y + rowDistance * (direction.y - plane.y);
         for (int x = 0; x < WIDTH; x++, floorX += floorStepX, floorY += floorStepY) {
            int idx = TEXSIZE * ((int)(TEXSIZE * (floorX - floorf(floorX))) & (TEXSIZE - 1)) + ((int)(TEXSIZE * (floorY - floorf(floorY))) & (TEXSIZE - 1));
            Color c = ((Color*)(y > HEIGHT/2.0f ? texturemap[3].data : texturemap[6].data))[idx];
            ((Color*)canvas.data)[x * HEIGHT + y] = (Color){c.r >> 1, c.g >> 1, c.b >> 1, c.a};
         }
      }

      for (int x = 0; x < WIDTH; ++x) {
         float raydirx = direction.x + plane.x * (x * 2.0f / WIDTH - 1.0f);
         float raydiry = direction.y + plane.y * (x * 2.0f / WIDTH - 1.0f);
         int mapX = player.x, mapY = player.y;
         float deltax = (raydirx == 0.0f ? INFINITY : fabsf(1.0f / raydirx));
         float deltay = (raydiry == 0.0f ? INFINITY : fabsf(1.0f / raydiry));
         float sideDistX = (raydirx < 0.0f ? player.x - mapX : mapX + 1.0f - player.x) * deltax;
         float sideDistY = (raydiry < 0.0f ? player.y - mapY : mapY + 1.0f - player.y) * deltay;
         int stepX = (raydirx < 0.0f ? -1 : 1), stepY = (raydiry < 0.0f ? -1 : 1), side;

         do {(sideDistX < sideDistY
            ? (sideDistX += deltax, mapX += stepX, side = 0)
            : (sideDistY += deltay, mapY += stepY, side = 1));
         } while (map[mapX][mapY] == 0);

         float perpWallDist = (side == 0 ? sideDistX - deltax : sideDistY - deltay);
         float wallx = (side == 0 ? player.y + perpWallDist * raydiry : player.x + perpWallDist * raydirx);
         int lineHeight = HEIGHT / perpWallDist;
         int drawStart = fmaxf(-lineHeight * 0.5f + HEIGHT/2.0f, 0.0f);
         int drawEnd = fminf(lineHeight * 0.5f + HEIGHT/2.0f, HEIGHT);
         int texid = map[mapX][mapY] - 1;
         int tx = ((side == 0 && raydirx > 0.0f) || (side == 1 && raydiry < 0.0f) ? TEXSIZE - (wallx - floorf(wallx)) * TEXSIZE - 1 : (wallx - floorf(wallx)) * TEXSIZE);
         float step = 1.0f * TEXSIZE / lineHeight;
         float texpos = (drawStart - HEIGHT/2.0f + lineHeight * 0.5f) * step;

         for (int y = drawStart; y < drawEnd; ++y, texpos += step) {
            Color c = ((Color*)texturemap[texid].data)[((int)texpos & (TEXSIZE - 1)) * TEXSIZE + tx];
            ((Color*)canvas.data)[x * HEIGHT + y] = (side == 1 ? (Color){c.r >> 1, c.g >> 1, c.b >> 1, c.a} : c);
         }
         zbuffer[x] = perpWallDist;
      }

      for (int i = 0; i < 19; ++i) sprites[i] = (Sprite){sprites[i].x, sprites[i].y, sprites[i].texture, i, (player.x - sprites[i].x) * (player.x - sprites[i].x) + (player.y - sprites[i].y) * (player.y - sprites[i].y)};
      qsort(sprites, 19, sizeof(Sprite), comp);

      for (int i = 0; i < 19; i++) {
         float invDet = 1.0f / (plane.x * direction.y - direction.x * plane.y);
         float transformX = invDet * (direction.y * (sprites[i].x - player.x) - direction.x * (sprites[i].y - player.y));
         float transformY = invDet * (-plane.y * (sprites[i].x - player.x) + plane.x * (sprites[i].y - player.y));
         int spriteScreenX = WIDTH/2.0f * (1 + transformX / transformY);
         int spriteSize = fabsf(HEIGHT / transformY);
         int drawStartY = fmaxf(-spriteSize * 0.5f + HEIGHT/2.0f, 0);
         int drawEndY = fminf(spriteSize * 0.5f + HEIGHT/2.0f, HEIGHT);
         int drawStartX = fmaxf(-spriteSize * 0.5f + spriteScreenX, 0);
         int drawEndX = fminf(spriteSize * 0.5f + spriteScreenX, WIDTH);
         float inverseSpriteSize = TEXSIZE * 1.0f / spriteSize;
         int halfScreenX = -spriteSize * 0.5f + spriteScreenX;
         for (int stripe = drawStartX; stripe < drawEndX; ++stripe) {
            if (transformY <= 0 || stripe < 0 || stripe >= WIDTH || transformY >= zbuffer[stripe]) continue;
            for (int y = drawStartY; y < drawEndY; ++y) {
               int ty = (y - HEIGHT/2.0f + spriteSize * 0.5f) * inverseSpriteSize;
               Color color = ((Color*)texturemap[sprites[i].texture].data)[TEXSIZE * ty + (int)((stripe - halfScreenX) * inverseSpriteSize)];
               if (color.a == 255) ((Color*)canvas.data)[stripe * HEIGHT + y] = color;
            }
         }
      }
      BeginDrawing();
      UpdateTexture(canvasTexture, canvas.data);
      DrawTexturePro(canvasTexture, (Rectangle){0, 0, -HEIGHT, WIDTH}, (Rectangle){0, GetScreenHeight(), GetScreenHeight(), GetScreenWidth()}, (Vector2){0, 0}, -90.0f, WHITE);
      EndDrawing();
   }
   for (int i = 0; i < 11; ++i) UnloadImage(texturemap[i]);
   UnloadTexture(canvasTexture);
   UnloadImage(canvas);
   CloseWindow();
}
