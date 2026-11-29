#include <math.h>
#include <raylib.h>
#include <raymath.h>

// constants
#define TARGET_FPS 3000
#define WIDTH 320
#define HEIGHT 200
#define UPSCALE_FACTOR 3

#define PLAYER_RADIUS 45.0f
#define MOVE_SPEED 5.0f
#define ROT_SPEED 2.0f

#define MAP_WIDTH 24
#define MAP_HEIGHT 24
#define TEXTURE_COUNT 8
#define TEXTURE_SIZE 64

const int floorTexture = 3;
const int ceilingTexture = 6;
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
   Image canvas = GenImageColor(HEIGHT, WIDTH, BLACK);
   Texture canvasTexture = LoadTextureFromImage(canvas);
   Color *pixels = canvas.data;

   Vector2 player = {22.0f, 11.5f};
   Vector2 direction = {-1.0f, 0.0f};
   Vector2 plane = {0.0f, 0.66f};

   // setup textures
   Image texturemap[TEXTURE_COUNT] = {
      LoadImage("assets/eagle.png"),
      LoadImage("assets/bricks.png"),
      LoadImage("assets/purplestone.png"),
      LoadImage("assets/graystone.png"),
      LoadImage("assets/bluestone.png"),
      LoadImage("assets/mossystone.png"),
      LoadImage("assets/planks.png"),
      LoadImage("assets/cobblestone.png"),
   };

   // flip the textures by 90 degrees to improve cache friendliness. since the whole engine
   // is handled vertically, it creates a lot of cache misses. This helps immensely
   for (int i = 0; i < TEXTURE_COUNT; ++i) {
      Color *data = texturemap[i].data;
      for (int x = 0; x < TEXTURE_SIZE; ++x) {
         for (int y = 0; y < x; ++y) {
            Color a = data[TEXTURE_SIZE * x + y];
            data[TEXTURE_SIZE * x + y] = data[TEXTURE_SIZE * y + x];
            data[TEXTURE_SIZE * y + x] = a;
         }
      }
   }

   // game loop
   while (!WindowShouldClose()) {
      // update controls
      if (IsKeyDown(KEY_W)) {
         float targetx = direction.x * MOVE_SPEED * GetFrameTime();
         float targety = direction.y * MOVE_SPEED * GetFrameTime();

         if (!WORLD_MAP[(int)(player.x + targetx * PLAYER_RADIUS)][(int)player.y]) player.x += targetx;
         if (!WORLD_MAP[(int)player.x][(int)(player.y + targety * PLAYER_RADIUS)]) player.y += targety;
      }

      if (IsKeyDown(KEY_S)) {
         float targetx = direction.x * MOVE_SPEED * GetFrameTime();
         float targety = direction.y * MOVE_SPEED * GetFrameTime();

         if (!WORLD_MAP[(int)(player.x - targetx * PLAYER_RADIUS)][(int)player.y]) player.x -= targetx;
         if (!WORLD_MAP[(int)player.x][(int)(player.y - targety * PLAYER_RADIUS)]) player.y -= targety;
      }

      if (IsKeyDown(KEY_D)) {
         float rotSpeed = ROT_SPEED * GetFrameTime();
         direction = Vector2Rotate(direction, -rotSpeed);
         plane = Vector2Rotate(plane, -rotSpeed);
      }

      if (IsKeyDown(KEY_A)) {
         float rotSpeed = ROT_SPEED * GetFrameTime();
         direction = Vector2Rotate(direction, rotSpeed);
         plane = Vector2Rotate(plane, rotSpeed);
      }

      // raycast
      ImageClearBackground(&canvas, BLACK);
      const float halfHeight = HEIGHT * 0.5f;
      const float inverseWidth = 1.0f / WIDTH;

      // floor casting
      Color *floorData = texturemap[floorTexture].data;
      Color *ceilingData = texturemap[ceilingTexture].data;
      for(int y = 0; y < HEIGHT; ++y) {
         float raydirx0 = direction.x - plane.x;
         float raydiry0 = direction.y - plane.y;
         float raydirx1 = direction.x + plane.x;
         float raydiry1 = direction.y + plane.y;

         int p = y - halfHeight;
         float rowDistance = halfHeight / p;

         float floorStepX = rowDistance * (raydirx1 - raydirx0) * inverseWidth;
         float floorStepY = rowDistance * (raydiry1 - raydiry0) * inverseWidth;
         float floorX = player.x + rowDistance * raydirx0;
         float floorY = player.y + rowDistance * raydiry0;

         for(int x = 0; x < WIDTH; x++) {
            int tx = (int)(TEXTURE_SIZE * (floorX - floorf(floorX))) & (TEXTURE_SIZE - 1);
            int ty = (int)(TEXTURE_SIZE * (floorY - floorf(floorY))) & (TEXTURE_SIZE - 1);
            int idx = TEXTURE_SIZE * ty + tx;

            floorX += floorStepX;
            floorY += floorStepY;

            // floor
            Color color = floorData[idx];
            color.r >>= 1;
            color.g >>= 1;
            color.b >>= 1;
            pixels[x * HEIGHT + y] = color;

            // ceiling
            color = ceilingData[idx];
            color.r >>= 1;
            color.g >>= 1;
            color.b >>= 1;
            pixels[x * HEIGHT + (HEIGHT - y - 1)] = color;
         }
      }

      // wall casting
      for (int x = 0; x < WIDTH; ++x) {
         float camx = (2.0f * x) * inverseWidth - 1.0f;
         float raydirx = direction.x + plane.x * camx;
         float raydiry = direction.y + plane.y * camx;
         float deltax = (raydirx == 0.0f ? INFINITY : fabsf(1.0f / raydirx));
         float deltay = (raydiry == 0.0f ? INFINITY : fabsf(1.0f / raydiry));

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
         float halfLineHeight = lineHeight * 0.5f;
         int drawStart = fmaxf(-halfLineHeight + halfHeight, 0.0f);
         int drawEnd = fminf(halfLineHeight + halfHeight, HEIGHT - 1);

         // handle textures
         int texid = WORLD_MAP[mapX][mapY] - 1;
         int tx = wallx * TEXTURE_SIZE;
         if ((side == 0 && raydirx > 0.0f) || (side == 1 && raydiry < 0.0f)) {
            tx = TEXTURE_SIZE - tx - 1;
         }

         float step = 1.0f * TEXTURE_SIZE / lineHeight;
         float texpos = (drawStart - halfHeight + halfLineHeight) * step;
         Color *pixelRow = &pixels[x * HEIGHT];
         Color *textureRow = &((Color*)texturemap[texid].data)[tx * TEXTURE_SIZE];

         for (int y = drawStart; y <= drawEnd; ++y) {
            int ty = (int)texpos & (TEXTURE_SIZE - 1);
            texpos += step;
            Color color = textureRow[ty];
            if (side == 1) {
               color.r >>= 1;
               color.g >>= 1;
               color.b >>= 1;
            }
            pixelRow[y] = color;
         }
      }

      BeginDrawing();
         UpdateTexture(canvasTexture, canvas.data);
         DrawTexturePro(canvasTexture, (Rectangle){0, 0, -(float)HEIGHT, (float)WIDTH}, (Rectangle){0, (float)GetScreenHeight(), (float)GetScreenHeight(), (float)GetScreenWidth()}, (Vector2){0, 0}, -90.0f, WHITE);
         DrawFPS(0, 0);
      EndDrawing();
   }

   // game cleanup
   UnloadTexture(canvasTexture);
   UnloadImage(canvas);
   CloseAudioDevice();
   CloseWindow();
}
