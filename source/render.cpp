#include "render.hpp"
#include <SRU/render.hpp>
#include <SRU/util.hpp>
#include <algorithm>

// helpers

static constexpr inline float decimal(float x) {
   return x - floorf(x);
}

static constexpr inline int clampTextureSize(int tpos, int textureSize) {
   return (tpos < 0 ? 0 : tpos >= textureSize ? textureSize - 1 : tpos);
}

static constexpr inline std::pair<int, float> calculateRaycastStep(float raydir, float delta, float player, int map) {
   int step = (raydir < 0.0f ? -1 : 1);
   float sideDist = (raydir < 0.0f ? (player - map) * delta : (map + 1.0f - player) * delta);
   return {step, sideDist};
}

static constexpr inline std::pair<float, float> calculateDistance(int side, float sideDistX, float sideDistY, float deltax, float deltay, float raydirx, float raydiry, Vector2 player) {
   float perpDist = (side ? sideDistY - deltay : sideDistX - deltax);
   float wallDist = decimal(side ? player.x + perpDist * raydirx : player.y + perpDist * raydiry);
   return {wallDist, perpDist};
}

static constexpr inline bool inBounds(int x, int y, const Level &level) {
   return x >= 0 && x < level.width && y >= 0 && y < level.height;
}

static constexpr inline uint32_t darkenColor(uint32_t color) {
   return color - ((color >> 1) & 0x7F7F7F7F) + ((color >> 3) & 0x1F1F1F1F); // 62.5% brightness
}

static constexpr inline float calculateFog(const Level &level, float distance) {
   return (!level.fogEnabled ? 1.0f : Clamp((level.fogEnd - distance) / (level.fogEnd - level.fogStart), 0.0f, 1.0f));
}

static constexpr inline uint32_t colorLerp(uint32_t a, uint32_t b, float t) {
   if (t == 1.0f) return a;
   const uint32_t ti = t * 256.0f + 0.5f;
   uint32_t out = a & 0xFF000000;
   for (int shift = 0; shift < 24; shift += 8) {
      const uint32_t ca = (a >> shift) & 0xFF;
      const uint32_t cb = (b >> shift) & 0xFF;
      const uint32_t co = (ca * ti + cb * (256 - ti)) >> 8;
      out |= co << shift;
   }
   return out;
}

static inline int levelAt(const Level &level, int x, int y) {
   return level.map[x * level.height + y];
}

// render engine

void initRenderEngine(RenderEngine &data, int width, int height, size_t spriteCount) {
   data.width = width;
   data.height = height;
   data.pixels.resize(width * height);
   data.zbuffer.resize(width * height);
   data.spriteOrder.resize(spriteCount);

   Image canvasImage {data.pixels.data(), width, height, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};
   data.canvasTexture = LoadTextureFromImage(canvasImage);
}

void cleanRenderEngine(RenderEngine &data) {
   UnloadTexture(data.canvasTexture);
}

void updateRenderEngine(RenderEngine &data, const Level &level, Vector2 player, Vector2 direction, float pitch, float jump, float fov) {
   const Vector2 plane = V2(direction.y, -direction.x) * fov;
   const int width = data.width;
   const int height = data.height;
   const int mapStartX = Clamp(player.x, 0, level.width - 1);
   const int mapStartY = Clamp(player.y, 0, level.height - 1);

   const float halfHeight = height * 0.5f;
   const float halfWidth = width * 0.5f;
   const float inverseWidth = 1.0f / width;
   const float focal = halfWidth / fov;
   const float halfFocal = focal * 0.5f;

   const float raydirx0 = direction.x - plane.x;
   const float raydiry0 = direction.y - plane.y;
   const float raydirx1 = direction.x + plane.x;
   const float raydiry1 = direction.y + plane.y;
   const float invDet = 1.0f / (plane.x * direction.y - direction.x * plane.y);

   const RaycasterImage &floorData = getImage(level.floor);
   const RaycasterImage &ceilingData = getImage(level.ceiling);

   const uint32_t *floorPixels = (uint32_t*)floorData.image.data;
   const uint32_t *ceilingPixels = (uint32_t*)ceilingData.image.data;
   const int floorTextureSize = floorData.width;
   const int ceilingTextureSize = ceilingData.width;

   std::uninitialized_fill_n(data.zbuffer.begin(), data.zbuffer.size(), INFINITY);

   // floor/ceiling casting
   for (int y = 0; y < height; ++y) {
      const uint32_t *pixels;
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

      const int row = y * width;
      const float fog = calculateFog(level, rowDistance);

      for (int x = 0; x < width; ++x, floorX += floorStepX, floorY += floorStepY) {
         const int tx = clampTextureSize(textureSize * decimal(floorX), textureSize);
         const int ty = clampTextureSize(textureSize * decimal(floorY), textureSize);
         const uint32_t color = pixels[textureSize * tx + ty];
         data.pixels[row + x] = colorLerp(darkenColor(color), level.fog, fog);
      }
   }

   // wall casting
   for (int x = 0; x < width; ++x) {
      const float camx = 2.0f * x * inverseWidth - 1.0f;
      const float raydirx = direction.x + plane.x * camx;
      const float raydiry = direction.y + plane.y * camx;
      const float deltax = (raydirx == 0.0f ? INFINITY : fabsf(1.0f / raydirx));
      const float deltay = (raydiry == 0.0f ? INFINITY : fabsf(1.0f / raydiry));
      int px = mapStartX, py = mapStartY, side = 0, tile = 0, lastTile = 0;

      auto [stepX, sideDistX] = calculateRaycastStep(raydirx, deltax, player.x, px);
      auto [stepY, sideDistY] = calculateRaycastStep(raydiry, deltay, player.y, py);
      data.hit.clear();

      do {
         if (sideDistX < sideDistY) {
            sideDistX += deltax;
            px += stepX;
            side = 0;
         }
         else {
            sideDistY += deltay;
            py += stepY;
            side = 1;
         }

         if (inBounds(px, py, level)) {
            tile = levelAt(level, px, py);
            if (tile != 0 && getImage(tile - 1).transparent && tile != lastTile) {
               auto [wallDist, perpDist] = calculateDistance(side, sideDistX, sideDistY, deltax, deltay, raydirx, raydiry, player);
               data.hit.emplace_back(px, py, tile, side, wallDist, perpDist);
            }
            lastTile = tile;
         }
         else break;
      }
      while (tile == 0 || getImage(tile - 1).transparent);

      auto [wallDist, perpDist] = calculateDistance(side, sideDistX, sideDistY, deltax, deltay, raydirx, raydiry, player);
      data.hit.emplace_back(px, py, tile, side, wallDist, perpDist);

      // draw the lines in reverse order
      for (auto it = data.hit.rbegin(); it != data.hit.rend(); ++it) {
         if (!inBounds(it->x, it->y, level)) continue;
         const float inversePerp = 1.0f / it->perpDist;
         const int lineHeight = focal * inversePerp;
         const float halfLineHeight = lineHeight * 0.5f;
         const float camZ = jump * inversePerp;

         const int drawStart = fmaxf(-halfLineHeight + halfHeight + pitch + camZ, 0.0f);
         const int drawEnd = fminf(halfLineHeight + halfHeight + pitch + camZ, height);

         const RaycasterImage &texture = getImage(it->i - 1);
         const uint32_t *texturePixels = (uint32_t*)texture.image.data;
         const int tsize = texture.width;

         const int tlerp = it->wallDist * tsize;
         const int tx = ((!it->side && raydirx > 0.0f) || (it->side && raydiry < 0.0f) ? tsize - tlerp - 1 : tlerp);
         const float fog = calculateFog(level, it->perpDist);
         const float step = 1.0f * tsize / lineHeight;
         float texpos = (drawStart - pitch - camZ - halfHeight + halfLineHeight) * step;

         for (int y = drawStart; y < drawEnd; ++y, texpos += step) {
            const int ty = clampTextureSize(texpos, tsize);
            const uint32_t color = texturePixels[tsize * ty + tx];
            // only render pixels that aren't transparent
            if ((color & 0xFF000000) == 0xFF000000) {
               const int idx = y * width + x;
               const uint32_t darkened = (it->side ? darkenColor(color) : color);
               data.pixels[idx] = colorLerp(darkened, level.fog, fog);
               data.zbuffer[idx] = it->perpDist;
            }
         }
      }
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
      const RaycasterImage &spriteTexture = getImage(sprite.texture);
      const uint32_t *spritePixels = (uint32_t*)spriteTexture.image.data;
      const int textureSize = spriteTexture.width;
      const int realTextureWidth = spriteTexture.image.width;

      // handle directional sprites. supports only and only 8 angles. Because I said so
      if (spriteTexture.directional) {
         float angle = atan2(player.y - sprite.y, player.x - sprite.x) + PI;
         int tpos = int(angle / (PI / 4.0f) + 0.5f) & 7;
         spritePixels = &spritePixels[tpos * textureSize];
      }

      const float spriteX = sprite.x - player.x;
      const float spriteY = sprite.y - player.y;
      const float transformX = invDet * (direction.y * spriteX - direction.x * spriteY);
      const float transformY = invDet * (-plane.y * spriteX + plane.x * spriteY);
      const float invTransformY = 1.0f / transformY;

      const int spriteScreenX = halfWidth * (1 + transformX * invTransformY);
      const int moveScreen = pitch + jump * invTransformY;
      const int spriteSize = fabsf(focal * invTransformY);
      const int halfSpriteSize = spriteSize / 2;

      const int drawStartY = fmaxf(-halfSpriteSize + halfHeight + moveScreen, 0);
      const int drawEndY = fminf(halfSpriteSize + halfHeight + moveScreen, height);
      const int drawStartX = fmaxf(-halfSpriteSize + spriteScreenX, 0);
      const int drawEndX = fminf(halfSpriteSize + spriteScreenX, width);

      const float invSize = textureSize * 1.0f / spriteSize;
      const int halfScreenX = -halfSpriteSize + spriteScreenX;
      const float move = -moveScreen - halfHeight + halfSpriteSize;
      const float fog = calculateFog(level, transformY);

      for (int x = drawStartX; x < drawEndX && transformY > 0.0f; ++x) {
         const int tx = (x - halfScreenX) * invSize;

         for (int y = drawStartY; y < drawEndY; ++y) {
            const int ty = (y + move) * invSize;
            const uint32_t color = spritePixels[realTextureWidth * ty + tx];
            const int idx = y * width + x;
            // only render the pixel if the alpha is 255
            if ((color & 0xFF000000) == 0xFF000000 && transformY < data.zbuffer[idx]) {
               data.pixels[idx] = colorLerp(color, level.fog, fog);
            }
         }
      }
   }
}

void renderRenderEngine(const RenderEngine &data) {
   const Vector2 window = getWindowSize();
   const Vector2 canvas = V2(data.width, data.height);
   const float scale = fminf(window.x / canvas.x, window.y / canvas.y);

   const Vector2 renderSize = canvas * scale;
   const Vector2 origin = renderSize * 0.5f;
   const Rectangle srcrec = R4(V2(), canvas);
   const Rectangle dstrec = R4(getWindowCenter(), renderSize);

   UpdateTexture(data.canvasTexture, data.pixels.data());
   DrawTexturePro(data.canvasTexture, srcrec, dstrec, origin, 0.0f, WHITE);
}
