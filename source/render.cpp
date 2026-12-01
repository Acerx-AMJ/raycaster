#include "render.hpp"
#include <SRU/render.hpp>
#include <SRU/util.hpp>
#include <algorithm>

// helpers

constexpr inline float decimal(float x) {
   return x - floorf(x);
}

constexpr inline int clampTextureSize(int tpos, int textureSize) {
   return (tpos < 0 ? 0 : tpos >= textureSize ? textureSize - 1 : tpos);
}

constexpr inline void calculateRaycastStep(float raydir, float delta, float player, int map, int &step, float &sideDist) {
   if (raydir < 0.0f) {
      step = -1;
      sideDist = (player - map) * delta;
   }
   else {
      step = 1;
      sideDist = (map + 1.0f - player) * delta;
   }
}

// render engine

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

void updateRenderEngine(RenderEngine &data, const Level &level, Vector2 player, Vector2 direction, float pitch, float jump, float fov) {
   const Vector2 plane = V2(direction.y, -direction.x) * fov;
   const int height = data.canvas.width; // I know, it's a little confusing but for
   const int width = data.canvas.height; // performance reasons, the engine flips them
   const float halfHeight = height * 0.5f;
   const float halfWidth = width * 0.5f;
   const float inverseWidth = 1.0f / width;
   const float focal = halfWidth / fov;
   const float halfFocal = focal * 0.5f;

   const float raydirx0 = direction.x - plane.x;
   const float raydiry0 = direction.y - plane.y;
   const float raydirx1 = direction.x + plane.x;
   const float raydiry1 = direction.y + plane.y;

   const Image &floorData = level.textures[level.floor];
   const Image &ceilingData = level.textures[level.ceiling];

   const Color *floorPixels = (Color*)floorData.data;
   const Color *ceilingPixels = (Color*)ceilingData.data;
   const int floorTextureSize = floorData.width;
   const int ceilingTextureSize = ceilingData.width;

   // floor/ceiling casting
   for (int y = 0; y < height; ++y) {
      const Color *pixels;
      int textureSize;
      float rowDistance;

      if (y > halfHeight + pitch) {
         rowDistance = (halfFocal + jump) / (y - halfHeight - pitch);
         pixels = floorPixels;
         textureSize = floorTextureSize;
      }
      else {
         rowDistance = (halfFocal - jump) / (halfHeight - y + pitch);
         pixels = ceilingPixels;
         textureSize = ceilingTextureSize;
      }

      const float floorStepX = rowDistance * (raydirx1 - raydirx0) * inverseWidth;
      const float floorStepY = rowDistance * (raydiry1 - raydiry0) * inverseWidth;
      float floorX = player.x + rowDistance * raydirx0;
      float floorY = player.y + rowDistance * raydiry0;

      for (int x = 0; x < width; ++x, floorX += floorStepX, floorY += floorStepY) {
         const int tx = clampTextureSize(textureSize * decimal(floorX), textureSize);
         const int ty = clampTextureSize(textureSize * decimal(floorY), textureSize);

         Color color = pixels[textureSize * ty + tx];
         color.r >>= 1;
         color.g >>= 1;
         color.b >>= 1;
         data.pixels[x * height + y] = color;
      }
   }

   // wall casting
   for (int x = 0; x < width; ++x) {
      const float camx = 2.0f * x * inverseWidth - 1.0f;
      const float raydirx = direction.x + plane.x * camx;
      const float raydiry = direction.y + plane.y * camx;
      const float deltax = (raydirx == 0.0f ? INFINITY : fabsf(1.0f / raydirx));
      const float deltay = (raydiry == 0.0f ? INFINITY : fabsf(1.0f / raydiry));
      int mapX = player.x;
      int mapY = player.y;

      float sideDistX, sideDistY, perpWallDist, wallx;
      int stepX, stepY, side;
      calculateRaycastStep(raydirx, deltax, player.x, mapX, stepX, sideDistX);
      calculateRaycastStep(raydiry, deltay, player.y, mapY, stepY, sideDistY);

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

      if (side == 0) {
         perpWallDist = sideDistX - deltax;
         wallx = decimal(player.y + perpWallDist * raydiry);
      }
      else {
         perpWallDist = sideDistY - deltay;
         wallx = decimal(player.x + perpWallDist * raydirx);
      }

      // draw the lines
      const float inversePerp = 1.0f / perpWallDist;
      const int lineHeight = focal * inversePerp;
      const float halfLineHeight = lineHeight * 0.5f;
      const float camZ = jump * inversePerp;

      const int drawStart = fmaxf(-halfLineHeight + halfHeight + pitch + camZ, 0.0f);
      const int drawEnd = fminf(halfLineHeight + halfHeight + pitch + camZ, height);

      const Image &texture = level.textures[level.map[mapX][mapY] - 1];
      const int textureSize = texture.width;

      int tx = wallx * textureSize;
      if ((side == 0 && raydirx > 0.0f) || (side == 1 && raydiry < 0.0f)) {
         tx = textureSize - tx - 1;
      }

      const float step = 1.0f * textureSize / lineHeight;
      float texpos = (drawStart - pitch - camZ - halfHeight + halfLineHeight) * step;
      const Color *textureRow = &((Color*)texture.data)[tx * textureSize];
      Color *pixelRow = &data.pixels[x * height];

      for (int y = drawStart; y < drawEnd; ++y, texpos += step) {
         Color color = textureRow[clampTextureSize(texpos, textureSize)];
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
      const float x = player.x - level.sprites[i].x;
      const float y = player.y - level.sprites[i].y;
      data.spriteOrder[i].index = i;
      data.spriteOrder[i].distance = x * x + y * y;
   }
   std::sort(data.spriteOrder.begin(), data.spriteOrder.end(), [](const SpriteOrder &a, const SpriteOrder &b) { return a.distance > b.distance; });

   for (size_t i = 0; i < level.sprites.size(); i++) {
      const Sprite &sprite = level.sprites[data.spriteOrder[i].index];
      const Image &spriteTexture = level.textures[sprite.texture];
      const Color *spritePixels = (Color*)spriteTexture.data;
      const int textureSize = spriteTexture.width;

      const float spriteX = sprite.x - player.x;
      const float spriteY = sprite.y - player.y;
      const float invDet = 1.0f / (plane.x * direction.y - direction.x * plane.y);
      const float transformX = invDet * (direction.y * spriteX - direction.x * spriteY);
      const float transformY = invDet * (-plane.y * spriteX + plane.x * spriteY);

      const int spriteScreenX = halfWidth * (1 + transformX / transformY);
      const int moveScreen = pitch + jump / transformY;
      const int spriteSize = fabsf(focal / transformY);
      const int halfSpriteSize = spriteSize / 2;

      const int drawStartY = fmaxf(-halfSpriteSize + halfHeight + moveScreen, 0);
      const int drawEndY = fminf(halfSpriteSize + halfHeight + moveScreen, height);
      const int drawStartX = fmaxf(-halfSpriteSize + spriteScreenX, 0);
      const int drawEndX = fminf(halfSpriteSize + spriteScreenX, width);

      const float inverseSpriteSize = textureSize * 1.0f / spriteSize;
      const int halfScreenX = -halfSpriteSize + spriteScreenX;

      for (int stripe = drawStartX; stripe < drawEndX; ++stripe) {
         if (stripe < 0 || stripe >= width || transformY <= 0.0f || transformY >= data.zbuffer[stripe]) {
            continue;
         }

         const int tx = (stripe - halfScreenX) * inverseSpriteSize;
         for (int y = drawStartY; y < drawEndY; ++y) {
            const int ty = (y - moveScreen - halfHeight + halfSpriteSize) * inverseSpriteSize;
            const Color color = spritePixels[textureSize * tx + ty];
            if (color.a == 255) data.pixels[stripe * height + y] = color;
         }
      }
   }
}

void renderRenderEngine(const RenderEngine &data) {
   const Vector2 window = getWindowSize();

   // data.canvas.width and data.canvas.height are swapped because of performance
   // reasons. and yes, renderSize calculation is correct. the two must be swapped
   // again because we rotate the canvas by -90 degrees
   const float scale = fminf(window.x / data.canvas.height, window.y / data.canvas.width);
   const Vector2 renderSize = V2(data.canvas.width, data.canvas.height) * scale;

   // we negate width as we rotate counter-clockwise, which makes the whole canvas
   // flip upside down. Raylib handles negative srcrec internally
   const Rectangle srcrec = R4(0, 0, -data.canvas.width, data.canvas.height);
   const Rectangle dstrec = R4(getWindowCenter(), renderSize);

   UpdateTexture(data.canvasTexture, data.canvas.data);
   DrawTexturePro(data.canvasTexture, srcrec, dstrec, getOrigin(renderSize), -90.0f, WHITE);
}
