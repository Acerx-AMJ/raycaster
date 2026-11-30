#include <algorithm>
#include <raylib.h>
#include <raymath.h>
#include <stdlib.h>
#include <vector>

// constants
constexpr int TARGET_FPS = 30;
constexpr int WIDTH = 320;
constexpr int HEIGHT = 200;
constexpr int UPSCALE_FACTOR = 4;

constexpr float FOV = 0.7f;
constexpr float MOVE_SPEED = 5.0f;
constexpr float SLIDE_MULTIPLIER = 1.5f;
constexpr float SPRINT_MULTIPLIER = 1.35f;
constexpr float ACCELERATION = 20.0f;
constexpr float DECELERATION = 40.0f;
constexpr float JUMP_RECOVERY = 250.0f;
constexpr float JUMP_HEIGHT = 85.0f;
constexpr float SLIDE_RECOVERY = 50.0f;
constexpr float SLIDE_HEIGHT = -50.0f;
constexpr float HEIGHT_SPEED_CHANGE = 90.0f;
constexpr float SLIDE_TIME = 1.0f;

constexpr int MAP_WIDTH = 24;
constexpr int MAP_HEIGHT = 24;
constexpr int TEXTURE_SIZE = 64;
constexpr int TEXTURE_COUNT = 11;
constexpr int SPRITE_COUNT = 19;

// computational constants
const float FOCAL = (WIDTH * 0.5f) / FOV;
const float HALF_FOCAL = FOCAL * 0.5f;
const float HALF_HEIGHT = HEIGHT * 0.5f;
const float HALF_WIDTH = WIDTH * 0.5f;
const float INVERSE_WIDTH = 1.0f / WIDTH;

// structures
struct Sprite {
   float x, y;
   int texture;
};

struct SpriteOrder {
   float distance;
   int index;
};

// map layout
const int floorTexture = 3;
const int ceilingTexture = 6;
const int WORLD_MAP[MAP_WIDTH][MAP_HEIGHT] = {
   {8,8,8,8,8,8,8,8,8,8,8,4,4,6,4,4,6,4,6,4,4,4,6,4},
   {8,0,0,0,0,0,0,0,0,0,8,4,0,0,0,0,0,0,0,0,0,0,0,4},
   {8,0,3,3,0,0,0,0,0,8,8,4,0,0,0,0,0,0,0,0,0,0,0,6},
   {8,0,0,3,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,6},
   {8,0,3,3,0,0,0,0,0,8,8,4,0,0,0,0,0,0,0,0,0,0,0,4},
   {8,0,0,0,0,0,0,0,0,0,8,4,0,0,0,0,0,6,6,6,0,6,4,6},
   {8,8,8,8,0,8,8,8,8,8,8,4,4,4,4,4,4,6,0,0,0,0,0,6},
   {7,7,7,7,0,7,7,7,7,0,8,0,8,0,8,0,8,4,0,4,0,6,0,6},
   {7,7,0,0,0,0,0,0,7,8,0,8,0,8,0,8,8,6,0,0,0,0,0,6},
   {7,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,8,6,0,0,0,0,0,4},
   {7,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,8,6,0,6,0,6,0,6},
   {7,7,0,0,0,0,0,0,7,8,0,8,0,8,0,8,8,6,4,6,0,6,6,6},
   {7,7,7,7,0,7,7,7,7,8,8,4,0,6,8,4,8,3,3,3,0,3,3,3},
   {2,2,2,2,0,2,2,2,2,4,6,4,0,0,6,0,6,3,0,0,0,0,0,3},
   {2,2,0,0,0,0,0,2,2,4,0,0,0,0,0,0,4,3,0,0,0,0,0,3},
   {2,0,0,0,0,0,0,0,2,4,0,0,0,0,0,0,4,3,0,0,0,0,0,3},
   {1,0,0,0,0,0,0,0,1,4,4,4,4,4,6,0,6,3,3,0,0,0,3,3},
   {2,0,0,0,0,0,0,0,2,2,2,1,2,2,2,6,6,0,0,5,0,5,0,5},
   {2,2,0,0,0,0,0,2,2,2,0,0,0,2,2,0,5,0,5,0,0,0,5,5},
   {2,0,0,0,0,0,0,0,2,0,0,0,0,0,2,5,0,5,0,5,0,5,0,5},
   {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,5},
   {2,0,0,0,0,0,0,0,2,0,0,0,0,0,2,5,0,5,0,5,0,5,0,5},
   {2,2,0,0,0,0,0,2,2,2,0,0,0,2,2,0,5,0,5,0,0,0,5,5},
   {2,2,2,2,1,2,2,2,2,2,2,1,2,2,2,5,5,5,5,5,5,5,5,5}
};

Sprite sprites[SPRITE_COUNT] = {
   {20.5, 11.5, 10}, //green light in front of playerstart
   //green lights in every room
   {18.5,4.5, 10},
   {10.0,4.5, 10},
   {10.0,12.5,10},
   {3.5, 6.5, 10},
   {3.5, 20.5,10},
   {3.5, 14.5,10},
   {14.5,20.5,10},

   //row of pillars in front of wall: fisheye test
   {18.5, 10.5, 9},
   {18.5, 11.5, 9},
   {18.5, 12.5, 9},

   //some barrels around the map
   {21.5, 1.5, 8},
   {15.5, 1.5, 8},
   {16.0, 1.8, 8},
   {16.2, 1.2, 8},
   {3.5,  2.5, 8},
   {9.5, 15.5, 8},
   {10.0, 15.1,8},
   {10.5, 15.8,8},
};

int main() {
   // init raylib
   SetTraceLogLevel(LOG_ERROR);
   InitWindow(WIDTH * UPSCALE_FACTOR, HEIGHT * UPSCALE_FACTOR, "Raycaster");
   SetTargetFPS(TARGET_FPS);
   InitAudioDevice();
   DisableCursor();

   // game state
   Image canvas = GenImageColor(HEIGHT, WIDTH, BLACK);
   Texture canvasTexture = LoadTextureFromImage(canvas);
   Color *pixels = (Color*)canvas.data;

   std::vector<float> zbuffer (WIDTH);
   std::vector<SpriteOrder> spriteOrder(SPRITE_COUNT);

   float pitch = 0.0f;
   float jump = 0.0f;
   float slideTimer = 0.0f;
   bool sliding = false;
   bool slideCooldown = false;

   Vector2 player = {22.0f, 11.5f};
   Vector2 velocity = {0, 0};
   Vector2 direction = {-1.0f, 0.0f};
   Vector2 plane = {0.0f, FOV};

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
      LoadImage("assets/barrel.png"),
      LoadImage("assets/pillar.png"),
      LoadImage("assets/lamp.png"),
   };

   // flip the textures by 90 degrees to improve cache friendliness. since the whole engine
   // is handled vertically, it creates a lot of cache misses. This helps immensely
   for (int i = 0; i < TEXTURE_COUNT; ++i) {
      Color *data = (Color*)texturemap[i].data;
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
      Vector2 delta = GetMouseDelta();
      float dt = GetFrameTime();

      if (delta.x != 0.0f || delta.y != 0.0f) {
         pitch = Clamp(pitch - delta.y * 0.2f * MOVE_SPEED, -200.0f, 200.0f);
         direction = Vector2Rotate(direction, delta.x * -0.001f * MOVE_SPEED);
         plane = Vector2Rotate(plane, delta.x * -0.001f * MOVE_SPEED);
      }

      Vector2 right = {direction.y, -direction.x};
      Vector2 move = {0, 0};
      if (IsKeyDown(KEY_W)) move = Vector2Add(move, direction);
      if (IsKeyDown(KEY_S)) move = Vector2Subtract(move, direction);
      if (IsKeyDown(KEY_D)) move = Vector2Add(move, right);
      if (IsKeyDown(KEY_A)) move = Vector2Subtract(move, right);

      move = Vector2Normalize(move);
      float acceleration = (move.x != 0.0f && move.y != 0.0f ? ACCELERATION : DECELERATION);
      float targetSpeed = MOVE_SPEED * (sliding ? SLIDE_MULTIPLIER : (IsKeyDown(KEY_LEFT_SHIFT) ? SPRINT_MULTIPLIER : 1.0f) + (jump / HEIGHT_SPEED_CHANGE));

      velocity = Vector2MoveTowards(velocity, Vector2Scale(move, targetSpeed), acceleration * dt);
      float speed = Vector2Length(velocity);
      Vector2 target = Vector2Scale(velocity, dt);
      Vector2 oldPlayer = player;

      if (!WORLD_MAP[(int)(player.x + target.x)][(int)player.y]) player.x += target.x;
      if (!WORLD_MAP[(int)player.x][(int)(player.y + target.y)]) player.y += target.y;

      if (IsKeyPressed(KEY_SPACE) && jump <= 0.0f) jump = JUMP_HEIGHT;
      if (IsKeyDown(KEY_C) && jump <= 0.0f && speed >= 0.5f && !slideCooldown && Vector2Length(Vector2Subtract(player, oldPlayer)) >= dt && IsKeyDown(KEY_W) && !IsKeyDown(KEY_S)) {
         slideTimer += dt;
         slideCooldown = (slideTimer >= SLIDE_TIME);
         jump = SLIDE_HEIGHT;
         sliding = true;
      }
      else {
         sliding = false;
         slideTimer = fmaxf(0.0f, slideTimer - dt);
         if (slideCooldown) {
            slideCooldown = (slideTimer > 0.0f);
         }
      }
      if (jump > 0.0f) jump = fmaxf(0.0f, jump - JUMP_RECOVERY * dt);
      if (jump < 0.0f) jump = fminf(0.0f, jump + SLIDE_RECOVERY * dt);

      // floor casting
      Color *floorData = (Color*)texturemap[floorTexture].data;
      Color *ceilingData = (Color*)texturemap[ceilingTexture].data;
   
      for(int y = 0; y < HEIGHT; ++y) {
         float raydirx0 = direction.x - plane.x;
         float raydiry0 = direction.y - plane.y;
         float raydirx1 = direction.x + plane.x;
         float raydiry1 = direction.y + plane.y;

         bool isFloor = (y > HALF_HEIGHT + pitch);
         int p = (isFloor ? y - HALF_HEIGHT - pitch : HALF_HEIGHT - y + pitch);
         float camZ = (isFloor ? HALF_FOCAL + jump : HALF_FOCAL - jump);
         float rowDistance = camZ / p;

         float floorStepX = rowDistance * (raydirx1 - raydirx0) * INVERSE_WIDTH;
         float floorStepY = rowDistance * (raydiry1 - raydiry0) * INVERSE_WIDTH;
         float floorX = player.x + rowDistance * raydirx0;
         float floorY = player.y + rowDistance * raydiry0;

         for(int x = 0; x < WIDTH; x++) {
            int tx = (int)(TEXTURE_SIZE * (floorX - floorf(floorX))) & (TEXTURE_SIZE - 1);
            int ty = (int)(TEXTURE_SIZE * (floorY - floorf(floorY))) & (TEXTURE_SIZE - 1);
            int idx = TEXTURE_SIZE * ty + tx;

            floorX += floorStepX;
            floorY += floorStepY;

            Color color = (isFloor ? floorData : ceilingData)[idx];
            color.r >>= 1;
            color.g >>= 1;
            color.b >>= 1;
            pixels[x * HEIGHT + y] = color;
         }
      }

      // wall casting
      for (int x = 0; x < WIDTH; ++x) {
         float camx = 2.0f * x * INVERSE_WIDTH - 1.0f;
         float raydirx = direction.x + plane.x * camx;
         float raydiry = direction.y + plane.y * camx;

         int mapX = player.x;
         int mapY = player.y;

         float deltax = (raydirx == 0.0f ? INFINITY : fabsf(1.0f / raydirx));
         float deltay = (raydiry == 0.0f ? INFINITY : fabsf(1.0f / raydiry));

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
            wallx -= floorf(wallx);
         }
         else {
            perpWallDist = sideDistY - deltay;
            wallx = player.x + perpWallDist * raydirx;
            wallx -= floorf(wallx);
         }

         // draw the lines
         float inversePerp = 1.0f / perpWallDist;
         int lineHeight = FOCAL * inversePerp;
         float halfLineHeight = lineHeight * 0.5f;
         float camZ = jump * inversePerp;

         int drawStart = fmaxf(-halfLineHeight + HALF_HEIGHT + pitch + camZ, 0.0f);
         int drawEnd = fminf(halfLineHeight + HALF_HEIGHT + pitch + camZ, HEIGHT);

         // handle textures
         int texid = WORLD_MAP[mapX][mapY] - 1;
         int tx = wallx * TEXTURE_SIZE;
         if ((side == 0 && raydirx > 0.0f) || (side == 1 && raydiry < 0.0f)) {
            tx = TEXTURE_SIZE - tx - 1;
         }

         float step = 1.0f * TEXTURE_SIZE / lineHeight;
         float texpos = (drawStart - pitch - camZ - HALF_HEIGHT + halfLineHeight) * step;
         Color *pixelRow = &pixels[x * HEIGHT];
         Color *textureRow = &((Color*)texturemap[texid].data)[tx * TEXTURE_SIZE];

         for (int y = drawStart; y < drawEnd; ++y) {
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
         zbuffer[x] = perpWallDist;
      }

      // sprite casting
      for (int i = 0; i < SPRITE_COUNT; ++i) {
         float x = player.x - sprites[i].x;
         float y = player.y - sprites[i].y;
         spriteOrder[i].index = i;
         spriteOrder[i].distance = x * x + y * y;
      }
      std::sort(spriteOrder.begin(), spriteOrder.end(), [](const SpriteOrder &a, const SpriteOrder &b) { return a.distance > b.distance; });

      for (int i = 0; i < SPRITE_COUNT; i++) {
         Sprite sprite = sprites[spriteOrder[i].index];
         Color *data = (Color*)texturemap[sprite.texture].data;

         float spriteX = sprite.x - player.x;
         float spriteY = sprite.y - player.y;
         float invDet = 1.0f / (plane.x * direction.y - direction.x * plane.y);
         float transformX = invDet * (direction.y * spriteX - direction.x * spriteY);
         float transformY = invDet * (-plane.y * spriteX + plane.x * spriteY);

         int spriteScreenX = HALF_WIDTH * (1 + transformX / transformY);
         int moveScreen = pitch + jump / transformY;
         int spriteSize = fabsf(FOCAL / transformY);
         int halfSpriteSize = spriteSize / 2;

         int drawStartY = fmaxf(-halfSpriteSize + HALF_HEIGHT + moveScreen, 0);
         int drawEndY = fminf(halfSpriteSize + HALF_HEIGHT + moveScreen, HEIGHT);
         int drawStartX = fmaxf(-halfSpriteSize + spriteScreenX, 0);
         int drawEndX = fminf(halfSpriteSize + spriteScreenX, WIDTH);

         float inverseSpriteSize = TEXTURE_SIZE * 1.0f / spriteSize;
         int halfScreenX = -halfSpriteSize + spriteScreenX;

         for (int stripe = drawStartX; stripe < drawEndX; ++stripe) {
            if (transformY <= 0 || stripe < 0 || stripe >= WIDTH || transformY >= zbuffer[stripe]) {
               continue;
            }

            int tx = (stripe - halfScreenX) * inverseSpriteSize;
            for (int y = drawStartY; y < drawEndY; ++y) {
               int ty = (y - moveScreen - HALF_HEIGHT + halfSpriteSize) * inverseSpriteSize;
               Color color = data[TEXTURE_SIZE * tx + ty];
               if (color.a == 255) pixels[stripe * HEIGHT + y] = color;
            }
         }
      }

      BeginDrawing();
         UpdateTexture(canvasTexture, canvas.data);
         DrawTexturePro(canvasTexture, {0, 0, -HEIGHT, WIDTH}, {0, (float)GetScreenHeight(), (float)GetScreenHeight(), (float)GetScreenWidth()}, {0, 0}, -90.0f, WHITE);
         DrawText(TextFormat("%.2f u/s", speed), 1, 1, 20.0f, WHITE);
      EndDrawing();
   }

   // game cleanup
   for (int i = 0; i < TEXTURE_COUNT; ++i) {
      UnloadImage(texturemap[i]);
   }

   UnloadTexture(canvasTexture);
   UnloadImage(canvas);
   CloseAudioDevice();
   CloseWindow();
}
