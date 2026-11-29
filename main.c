#include <math.h>
#include <raylib.h>
#include <raymath.h>

// constants
#define TARGET_FPS 30
#define WIDTH 320
#define HEIGHT 200
#define UPSCALE_FACTOR 3

#define MOVE_SPEED 5.0f
#define ROT_SPEED 1.5f

#define MAP_WIDTH 24
#define MAP_HEIGHT 24

const int WORLD_MAP[MAP_WIDTH][MAP_HEIGHT] = {
   {4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,7,7,7,7,7,7,7,7},
   {4,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,7,0,0,0,0,0,0,7},
   {4,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,7},
   {4,0,2,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,7},
   {4,0,3,0,0,0,0,0,0,0,0,0,0,0,0,0,7,0,0,0,0,0,0,7},
   {4,0,4,0,0,0,0,5,5,5,5,5,5,5,5,5,7,7,0,7,7,7,7,7},
   {4,0,5,0,0,0,0,5,0,5,0,5,0,5,0,5,7,0,0,0,7,7,7,1},
   {4,0,6,0,0,0,0,5,0,0,0,0,0,0,0,5,7,0,0,0,0,0,0,8},
   {4,0,7,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,7,7,7,1},
   {4,0,8,0,0,0,0,5,0,0,0,0,0,0,0,5,7,0,0,0,0,0,0,8},
   {4,0,0,0,0,0,0,5,0,0,0,0,0,0,0,5,7,0,0,0,7,7,7,1},
   {4,0,0,0,0,0,0,5,5,5,5,0,5,5,5,5,7,7,7,7,7,7,7,1},
   {6,6,6,6,6,6,6,6,6,6,6,0,6,6,6,6,6,6,6,6,6,6,6,6},
   {8,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,4},
   {6,6,6,6,6,6,0,6,6,6,6,0,6,6,6,6,6,6,6,6,6,6,6,6},
   {4,4,4,4,4,4,0,4,4,4,6,0,6,2,2,2,2,2,2,2,3,3,3,3},
   {4,0,0,0,0,0,0,0,0,4,6,0,6,2,0,0,0,0,0,2,0,0,0,2},
   {4,0,0,0,0,0,0,0,0,0,0,0,6,2,0,0,5,0,0,2,0,0,0,2},
   {4,0,0,0,0,0,0,0,0,4,6,0,6,2,0,0,0,0,0,2,2,0,2,2},
   {4,0,6,0,6,0,0,0,0,4,6,0,0,0,0,0,5,0,0,0,0,0,0,2},
   {4,0,0,5,0,0,0,0,0,4,6,0,6,2,0,0,0,0,0,2,2,0,2,2},
   {4,0,6,0,6,0,0,0,0,4,6,0,6,2,0,0,5,0,0,2,0,0,0,2},
   {4,0,0,0,0,0,0,0,0,4,6,0,6,2,0,0,0,0,0,2,0,0,0,2},
   {4,4,4,4,4,4,4,4,4,4,1,1,1,2,2,2,2,2,2,3,3,3,3,3}
};

int main() {
   // init raylib
   SetTraceLogLevel(LOG_ERROR);
   InitWindow(WIDTH * UPSCALE_FACTOR, HEIGHT * UPSCALE_FACTOR, "Raycaster");
   SetTargetFPS(TARGET_FPS);
   InitAudioDevice();

   // game state
   Image canvas = GenImageColor(WIDTH, HEIGHT, BLACK);
   Texture canvasTexture = LoadTextureFromImage(canvas);
   Color *pixels = canvas.data;

   Vector2 player = {22.0f, 11.5f};
   Vector2 direction = {-1.0f, 0.0f};
   Vector2 plane = {0.0f, 0.66f};

   const int texSize = 64;
   Image texturemap[8] = {
      LoadImage("assets/eagle.png"),
      LoadImage("assets/bricks.png"),
      LoadImage("assets/purplestone.png"),
      LoadImage("assets/graystone.png"),
      LoadImage("assets/bluestone.png"),
      LoadImage("assets/mossystone.png"),
      LoadImage("assets/planks.png"),
      LoadImage("assets/cobblestone.png"),
   };

   // game loop
   while (!WindowShouldClose()) {
      // update controls
      if (IsKeyDown(KEY_W)) {
         float targetx = direction.x * MOVE_SPEED * GetFrameTime();
         float targety = direction.y * MOVE_SPEED * GetFrameTime();

         if (!WORLD_MAP[(int)(player.x + targetx)][(int)player.y]) player.x += targetx;
         if (!WORLD_MAP[(int)player.x][(int)(player.y + targety)]) player.y += targety;
      }

      if (IsKeyDown(KEY_S)) {
         float targetx = direction.x * MOVE_SPEED * GetFrameTime();
         float targety = direction.y * MOVE_SPEED * GetFrameTime();

         if (!WORLD_MAP[(int)(player.x - targetx)][(int)player.y]) player.x -= targetx;
         if (!WORLD_MAP[(int)player.x][(int)(player.y - targety)]) player.y -= targety;
      }

      if (IsKeyDown(KEY_D)) {
         float rotSpeed = ROT_SPEED * GetFrameTime();
         float oldDirX = direction.x;
         direction.x = direction.x * cos(-rotSpeed) - direction.y * sin(-rotSpeed);
         direction.y = oldDirX * sin(-rotSpeed) + direction.y * cos(-rotSpeed);
         float oldPlaneX = plane.x;
         plane.x = plane.x * cos(-rotSpeed) - plane.y * sin(-rotSpeed);
         plane.y = oldPlaneX * sin(-rotSpeed) + plane.y * cos(-rotSpeed);
      }

      if (IsKeyDown(KEY_A)) {
         float rotSpeed = ROT_SPEED * GetFrameTime();
         float oldDirX = direction.x;
         direction.x = direction.x * cos(rotSpeed) - direction.y * sin(rotSpeed);
         direction.y = oldDirX * sin(rotSpeed) + direction.y * cos(rotSpeed);
         float oldPlaneX = plane.x;
         plane.x = plane.x * cos(rotSpeed) - plane.y * sin(rotSpeed);
         plane.y = oldPlaneX * sin(rotSpeed) + plane.y * cos(rotSpeed);
      }

      // raycast
      ImageClearBackground(&canvas, BLACK);
      for (int x = 0; x < WIDTH; ++x) {
         float camx = 2.0f * x / (float)WIDTH - 1.0f;
         float raydirx = direction.x + plane.x * camx;
         float raydiry = direction.y + plane.y * camx;
         float deltax = raydirx == 0.0f ? INFINITY : fabsf(1.0f / raydirx);
         float deltay = raydiry == 0.0f ? INFINITY : fabsf(1.0f / raydiry);

         int mapX = player.x;
         int mapY = player.y;

         float sideDistX, sideDistY, perpWallDist, wallx;
         int stepX, stepY, side;

         // calculate correct steps
         if (raydirx < 0.0f) {
            stepX = -1;
            sideDistX = (player.x - mapX) * deltax;
         }
         else {
            stepX = 1;
            sideDistX = (mapX + 1.0f - player.x) * deltax;
         }

         if (raydiry < 0) {
            stepY = -1;
            sideDistY = (player.y - mapY) * deltay;
         }
         else {
            stepY = 1;
            sideDistY = (mapY + 1.0f - player.y) * deltay;
         }

         // perform the DDA steps
         do {
            if (sideDistX < sideDistY) {
               sideDistX += deltax;
               mapX += stepX;
               side = 0;
            }
            else {
               sideDistY += deltay;
               mapY += stepY;
               side = 1;
            }
         }
         while (WORLD_MAP[mapX][mapY] == 0);

         // calculate the distance to the wall
         if (side == 0) {
            perpWallDist = sideDistX - deltax;
            wallx = player.y + perpWallDist * raydiry;
            wallx -= floorf((wallx));
         }
         else {
            perpWallDist = sideDistY - deltay;
            wallx = player.x + perpWallDist * raydirx;
            wallx -= floorf((wallx));
         }

         // draw the lines
         int lineHeight = HEIGHT / perpWallDist;
         int drawStart = fmaxf(-lineHeight / 2.0f + HEIGHT / 2.0f, 0.0f);
         int drawEnd = fminf(lineHeight / 2.0f + HEIGHT / 2.0f, HEIGHT - 1);

         // handle textures
         int texid = WORLD_MAP[mapX][mapY] - 1;
         int tx = (wallx - floorf(wallx)) * texSize;
         if(side == 0 && raydirx > 0.0f) tx = texSize - tx - 1;
         if(side == 1 && raydiry < 0.0f) tx = texSize - tx - 1;

         float step = 1.0f * texSize / lineHeight;
         float texpos = (drawStart - HEIGHT / 2.0f + lineHeight / 2.0f) * step;
         Color *data = texturemap[texid].data;

         for (int y = drawStart; y < drawEnd; ++y) {
            int ty = (int)texpos & (texSize - 1);
            texpos += step;
            Color color = data[ty * texSize + tx];
            if (side == 1) {
               color.r *= 0.8f;
               color.g *= 0.8f;
               color.b *= 0.8f;
            }
            pixels[y * WIDTH + x] = color;
         }
      }

      BeginDrawing();
         UpdateTexture(canvasTexture, canvas.data);
         DrawTexturePro(canvasTexture, (Rectangle){0, 0, (float)WIDTH, (float)HEIGHT}, (Rectangle){0, 0, (float)GetScreenWidth(), (float)GetScreenHeight()}, (Vector2){0, 0}, 0, WHITE);
         DrawFPS(0, 0);
      EndDrawing();
   }

   // game cleanup
   UnloadTexture(canvasTexture);
   UnloadImage(canvas);
   CloseAudioDevice();
   CloseWindow();
}
