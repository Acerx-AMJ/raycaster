#include <raylib.h>

const int TARGET_FPS = 30;
const int WIDTH = 400;
const int HEIGHT = 300;
const int SIZE = WIDTH * HEIGHT;
const int UPSCALE_FACTOR = 2;

int main() {
   SetTraceLogLevel(LOG_ERROR);
   InitWindow(WIDTH * UPSCALE_FACTOR, HEIGHT * UPSCALE_FACTOR, "Raycaster");
   SetTargetFPS(TARGET_FPS);
   InitAudioDevice();

   Image canvas = GenImageColor(WIDTH, HEIGHT, BLACK);
   Texture canvasTexture = LoadTextureFromImage(canvas);
   Color *pixels = canvas.data;

   int x = 0;
   int y = 0;
   int dirx = 1;
   int diry = 1;

   while (!WindowShouldClose()) {
      x += dirx;
      y += diry;
      if (x >= WIDTH) { x = WIDTH - 1; dirx = -dirx; }
      if (x < 0) { x = 0; dirx = -dirx; }
      if (y >= HEIGHT) { y = HEIGHT - 1; diry = -diry; }
      if (y < 0) { y = 0; diry = -diry; }
      pixels[y * WIDTH + x] = RED;

      BeginDrawing();
         // ImageClearBackground(&canvas, BLACK);
         UpdateTexture(canvasTexture, canvas.data);
         ClearBackground(BLACK);
         DrawTexturePro(canvasTexture, (Rectangle){0, 0, (float)WIDTH, (float)HEIGHT}, (Rectangle){0, 0, (float)GetScreenWidth(), (float)GetScreenHeight()}, (Vector2){0, 0}, 0, WHITE);
         DrawFPS(0, 0);
      EndDrawing();
   }

   UnloadTexture(canvasTexture);
   UnloadImage(canvas);
   CloseAudioDevice();
   CloseWindow();
}
