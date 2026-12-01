#include "render.hpp"
#include <SRU/render.hpp>
#include <SRU/util.hpp>
#include <algorithm>

void initRenderEngine(RenderEngine &data, int width, int height, size_t spriteCount) {
   data.canvas = GenImageColor(height, width, BLACK);
   data.canvasTexture = LoadTextureFromImage(data.canvas);
   data.pixels = (Color*)data.canvas.data;
   data.zbuffer.resize(width);
   data.spriteOrder.resize(spriteCount);
}

void cleanRenderEngine(RenderEngine &data) {
   UnloadTexture(data.canvasTexture);
   UnloadImage(data.canvas);
}

void updateRenderEngine(RenderEngine &data, const Level &level, Vector2 player, Vector2 direction, Vector2 plane, float pitch, float jump, float fov) {
   const int height = data.canvas.width; // I know, a little confusing
   const int width = data.canvas.height;
   const float halfHeight = height * 0.5f;
   const float halfWidth = width * 0.5f;
   const float inverseWidth = 1.0f / width;
   const float focal = halfWidth / fov;
   const float halfFocal = focal * 0.5f;

   Color *floorData = (Color*)level.textures[level.floor].data;
   Color *ceilingData = (Color*)level.textures[level.ceiling].data;
   int floorTextureSize = level.textures[level.floor].width;
   int ceilingTextureSize = level.textures[level.ceiling].width;

   // floor casting
   for(int y = 0; y < height; ++y) {
      float raydirx0 = direction.x - plane.x;
      float raydiry0 = direction.y - plane.y;
      float raydirx1 = direction.x + plane.x;
      float raydiry1 = direction.y + plane.y;

      bool isFloor = (y > halfHeight + pitch);
      int p = (isFloor ? y - halfHeight - pitch : halfHeight - y + pitch);
      float camZ = (isFloor ? halfFocal + jump : halfFocal - jump);
      float rowDistance = camZ / p;

      float floorStepX = rowDistance * (raydirx1 - raydirx0) * inverseWidth;
      float floorStepY = rowDistance * (raydiry1 - raydiry0) * inverseWidth;
      float floorX = player.x + rowDistance * raydirx0;
      float floorY = player.y + rowDistance * raydiry0;
      int textureSize = (isFloor ? floorTextureSize : ceilingTextureSize);

      for(int x = 0; x < width; x++) {
         int tx = (int)(textureSize * (floorX - floorf(floorX))) & (textureSize - 1);
         int ty = (int)(textureSize * (floorY - floorf(floorY))) & (textureSize - 1);
         int idx = textureSize * ty + tx;

         floorX += floorStepX;
         floorY += floorStepY;

         Color color = (isFloor ? floorData : ceilingData)[idx];
         color.r >>= 1;
         color.g >>= 1;
         color.b >>= 1;
         data.pixels[x * height + y] = color;
      }
   }

   // wall casting
   for (int x = 0; x < width; ++x) {
      float camx = 2.0f * x * inverseWidth - 1.0f;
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
      while (level.map[mapX][mapY] == 0);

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
      int lineHeight = focal * inversePerp;
      float halfLineHeight = lineHeight * 0.5f;
      float camZ = jump * inversePerp;

      int drawStart = fmaxf(-halfLineHeight + halfHeight + pitch + camZ, 0.0f);
      int drawEnd = fminf(halfLineHeight + halfHeight + pitch + camZ, height);

      // handle textures
      int texid = level.map[mapX][mapY] - 1;
      int textureSize = level.textures[texid].width;
      int tx = wallx * textureSize;
      if ((side == 0 && raydirx > 0.0f) || (side == 1 && raydiry < 0.0f)) {
         tx = textureSize - tx - 1;
      }

      float step = 1.0f * textureSize / lineHeight;
      float texpos = (drawStart - pitch - camZ - halfHeight + halfLineHeight) * step;
      Color *pixelRow = &data.pixels[x * height];
      Color *textureRow = &((Color*)level.textures[texid].data)[tx * textureSize];

      for (int y = drawStart; y < drawEnd; ++y) {
         int ty = (int)texpos & (textureSize - 1);
         texpos += step;
         Color color = textureRow[ty];
         if (side == 1) {
            color.r >>= 1;
            color.g >>= 1;
            color.b >>= 1;
         }
         pixelRow[y] = color;
      }
      data.zbuffer[x] = perpWallDist;
   }

   // sprite casting
   for (size_t i = 0; i < level.sprites.size(); ++i) {
      float x = player.x - level.sprites[i].x;
      float y = player.y - level.sprites[i].y;
      data.spriteOrder[i].index = i;
      data.spriteOrder[i].distance = x * x + y * y;
   }
   std::sort(data.spriteOrder.begin(), data.spriteOrder.end(), [](const SpriteOrder &a, const SpriteOrder &b) { return a.distance > b.distance; });

   for (size_t i = 0; i < level.sprites.size(); i++) {
      Sprite sprite = level.sprites[data.spriteOrder[i].index];
      Color *spritePixels = (Color*)level.textures[sprite.texture].data;
      int textureSize = level.textures[sprite.texture].width;

      float spriteX = sprite.x - player.x;
      float spriteY = sprite.y - player.y;
      float invDet = 1.0f / (plane.x * direction.y - direction.x * plane.y);
      float transformX = invDet * (direction.y * spriteX - direction.x * spriteY);
      float transformY = invDet * (-plane.y * spriteX + plane.x * spriteY);

      int spriteScreenX = halfWidth * (1 + transformX / transformY);
      int moveScreen = pitch + jump / transformY;
      int spriteSize = fabsf(focal / transformY);
      int halfSpriteSize = spriteSize / 2;

      int drawStartY = fmaxf(-halfSpriteSize + halfHeight + moveScreen, 0);
      int drawEndY = fminf(halfSpriteSize + halfHeight + moveScreen, height);
      int drawStartX = fmaxf(-halfSpriteSize + spriteScreenX, 0);
      int drawEndX = fminf(halfSpriteSize + spriteScreenX, width);

      float inverseSpriteSize = textureSize * 1.0f / spriteSize;
      int halfScreenX = -halfSpriteSize + spriteScreenX;

      for (int stripe = drawStartX; stripe < drawEndX; ++stripe) {
         if (transformY <= 0 || stripe < 0 || stripe >= width || transformY >= data.zbuffer[stripe]) {
            continue;
         }

         int tx = (stripe - halfScreenX) * inverseSpriteSize;
         for (int y = drawStartY; y < drawEndY; ++y) {
            int ty = (y - moveScreen - halfHeight + halfSpriteSize) * inverseSpriteSize;
            Color color = spritePixels[textureSize * tx + ty];
            if (color.a == 255) data.pixels[stripe * height + y] = color;
         }
      }
   }
}

void renderRenderEngine(const RenderEngine &data) {
   Vector2 screenSize = getWindowSize();
   UpdateTexture(data.canvasTexture, data.canvas.data);
   DrawTexturePro(data.canvasTexture, R4(0, 0, -data.canvas.width, data.canvas.height), R4(0, screenSize.y, screenSize.y, screenSize.x), V2(), -90.0f, WHITE);
}
