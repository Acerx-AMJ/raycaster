#include "data.hpp"
#include <SRU/file.hpp>
#include <SRU/util.hpp>
#include <filesystem>

static std::vector<RaycasterImage> images;

// texture loader

RaycasterImage loadRaycasterImage(const char *path, int directionalSize, bool directional, bool sprite) {
   Image image = LoadImage(path);

   // could not load the image
   if (!IsImageValid(image)) {
      printf("ERROR: image '%s' is malformed or does not exist.\n", path);
      exit(EXIT_FAILURE);
   }

   const int realWidth = (directional ? directionalSize : image.width);
   const int realHeight = (directional ? directionalSize : image.height);

   // don't allow negative texture sizes
   if (realWidth <= 0 || realHeight <= 0) {
      printf("ERROR: texture's '%s' width (%d) and/or height (%d) is invalid. They both must be non-zero.\n", path, realWidth, realHeight);
      exit(EXIT_FAILURE);
   }

   // check for any transparent pixels
   Color *data = (Color*)image.data;
   int size = realWidth * realHeight;
   bool transparent = false;

   for (int i = 0; !sprite && i < size; ++i) {
      if (data[i].a != 255) {
         transparent = true;
         break;
      }
   }
   return {image, realWidth, realHeight, directional, sprite, transparent};
}

// load all textures

void loadImages() {
   std::error_code ec;
   if (!std::filesystem::exists("data/textures") || ec.value()) {
      printf("ERROR: file 'data/textures' could not be loaded.\n");
      exit(EXIT_FAILURE);
   }

   std::vector<Line> lines = getKeyValueVectorFromFile("data/textures");
   for (const auto &[field, value]: lines) {
      const char *src = TextFormat("assets/%s.png", field.c_str());
      if (!std::filesystem::exists(src, ec) || ec.value()) {
         printf("ERROR: file 'data/textures' is malformed. Texture '%s' does not exist.\n", src);
         exit(EXIT_FAILURE);
      }

      if (value.empty()) {
         images.push_back(loadRaycasterImage(src, 0, false, false));
         continue;
      }

      int directionalSize = 0;
      bool isSprite = false;
      bool isDirectional = false;
      bool ok = true;

      std::vector<Line> properties = getDictionaryValue(value, ',', ':', &ok);
      for (const auto &[property, propertyValue]: properties) {
         if (property == "sprite") {
            isSprite = getBoolValue(propertyValue, &ok);
            if (!ok) {
               printf("ERROR: file 'data/textures' is malformed. Expected property 'sprite' to be a boolean.\n");
               exit(EXIT_FAILURE);
            }
         }
         else if (property == "directional") {
            directionalSize = getIntValue(propertyValue, &ok);
            isDirectional = true;
            if (!ok) {
               printf("ERROR: file 'data/textures' is malformed. Expected property 'directional' to be an integer.\n");
               exit(EXIT_FAILURE);
            }
         }
         else {
            printf("WARNING: file 'data/textures' is malformed. Property '%s' is not a valid property.\n", property.c_str());
         }
      }
      images.push_back(loadRaycasterImage(src, directionalSize, isDirectional, isSprite));
   }
}

void unloadImages() {
   for (const RaycasterImage &image: images) {
      UnloadImage(image.image);
   }
}

const RaycasterImage &getImage(int i) {
   return images[i];
}

// load levels

void loadLevel(Level &level, const std::string &name) {
   std::string path = "data/" + name;
   std::error_code ec;
   if (!std::filesystem::exists(path) || ec.value()) {
      printf("ERROR: level '%s' does not exist.\n", path.c_str());
      exit(EXIT_FAILURE);
   }

   std::unordered_map<std::string, std::string> data = getKeyValuePairFromFile(path);
   auto width = data.find("width");
   auto height = data.find("height");
   auto floor = data.find("floor");
   auto ceiling = data.find("ceiling");
   auto map = data.find("map");
   auto end = data.end();

   if (width == end || height == end || floor == end || ceiling == end || map == end) {
      printf("ERROR: level '%s' is missing one or more of the required attributes: width, height, floor, ceiling, map.\n", path.c_str());
      exit(EXIT_FAILURE);
   }

   int imgCount = images.size();
   bool ok = true, ok2 = true;

   level.width = getIntValue(width->second, &ok);
   if (!ok || level.width <= 0 || level.width > 512) {
      printf("ERROR: level '%s' is malformed: width is supposed to be an integer in range [1, 512].\n", path.c_str());
      exit(EXIT_FAILURE);
   }

   level.height = getIntValue(height->second, &ok);
   if (!ok || level.height <= 0 || level.height > 512) {
      printf("ERROR: level '%s' is malformed: height is supposed to be an integer in range [1, 512].\n", path.c_str());
      exit(EXIT_FAILURE);
   }

   level.floor = getIntValue(floor->second, &ok) - 1;
   if (!ok || level.floor < 0 || level.floor >= imgCount || images[level.floor].sprite) {
      printf("ERROR: level '%s' is malformed: floor is supposed to be an integer in range [1, %d] and must not be a sprite.\n", path.c_str(), imgCount);
      exit(EXIT_FAILURE);
   }

   level.ceiling = getIntValue(ceiling->second, &ok) - 1;
   if (!ok || level.ceiling < 0 || level.ceiling >= imgCount || images[level.ceiling].sprite) {
      printf("ERROR: level '%s' is malformed: ceiling is supposed to be an integer in range [1, %d] and must not be a sprite.\n", path.c_str(), imgCount);
      exit(EXIT_FAILURE);
   }

   level.map = getIntArrayValue(map->second, ',', &ok);
   if (!ok || (int)level.map.size() != level.width * level.height) {
      printf("ERROR: level '%s' is malformed: map is supposed to be an array of integers of size %d.\n", path.c_str(), level.width * level.height);
      exit(EXIT_FAILURE);
   }

   for (int i: level.map) {
      if (i < 0 || i > imgCount || (i != 0 && images[i-1].sprite)) {
         printf("ERROR: level '%s' is malformed: map must only contain integers in range [0, %d] and must not be a sprite.\n", path.c_str(), imgCount);
         exit(EXIT_FAILURE);
      }
   }

   if (auto it = data.find("sprites"); it != end) {
      std::vector<std::string> lines = getArrayValue(it->second);
      level.sprites.reserve(lines.size());

      for (const std::string &line: lines) {
         std::vector<std::string> data = getArrayValue(line, ';');
         if (data.size() != 3) {
            printf("ERROR: level '%s' is malformed: sprites must contain arrays of size 3.\n", path.c_str());
            exit(EXIT_FAILURE);
         }

         Sprite sprite;
         sprite.x = getFloatValue(data[0], &ok);
         sprite.y = getFloatValue(data[1], &ok2);
         if (!ok || sprite.x < 0.0f || sprite.x > level.width || !ok2 || sprite.y < 0.0f || sprite.y > level.height) {
            printf("ERROR: level '%s' is malformed: sprites position must be floats and be located inside of the map.\n", path.c_str());
            exit(EXIT_FAILURE);
         }

         sprite.texture = getIntValue(data[2], &ok) - 1;
         if (!ok || sprite.texture < 0 || sprite.texture >= imgCount || !images[sprite.texture].sprite) {
            printf("ERROR: level '%s' is malformed: sprites texture must be an integer in range [1, %d] and must be a sprite.\n", path.c_str(), imgCount);
            exit(EXIT_FAILURE);
         }
         level.sprites.push_back(sprite);
      }
   }

   if (auto it = data.find("playerpos"); it != end) {
      level.playerPos = getV2Value(it->second, ',', &ok);
      if (!ok || level.playerPos.x < 0.0f || level.playerPos.x > level.width || level.playerPos.y < 0.0f || level.playerPos.y > level.height) {
         printf("ERROR: level '%s' is malformed: player position must be a vector2 and be located inside of the map.\n", path.c_str());
         exit(EXIT_FAILURE);
      }
   }

   if (auto it = data.find("playerdir"); it != end) {
      level.playerDir = Vector2Normalize(getV2Value(it->second, ',', &ok));
      if (!ok) {
         printf("ERROR: level '%s' is malformed: player direction must be a vector2.\n", path.c_str());
         exit(EXIT_FAILURE);
      }
   }

   if (auto it = data.find("fogcolor"); it != end) {
      Color fogcolor = getColorValue(it->second, ',', &ok);
      level.fog = *reinterpret_cast<uint32_t*>(&fogcolor);
      if (!ok) {
         printf("ERROR: level '%s' is malformed: fog color must be a color (3 or 4 floats [0;1]).\n", path.c_str());
         exit(EXIT_FAILURE);
      }
   }

   if (auto it = data.find("fogstart"); it != end) {
      level.fogStart = getFloatValue(it->second, &ok);
      if (!ok || level.fogStart < 0.0f) {
         printf("ERROR: level '%s' is malformed: fog start must be a float >= 0.\n", path.c_str());
         exit(EXIT_FAILURE);
      }
   }

   if (auto it = data.find("fogend"); it != end) {
      level.fogEnd = getFloatValue(it->second, &ok);
      if (!ok || level.fogEnd < 0.0f || level.fogEnd <= level.fogStart) {
         printf("ERROR: level '%s' is malformed: fog distance must be a float > fogstart.\n", path.c_str());
         exit(EXIT_FAILURE);
      }
   }

   if (auto it = data.find("fogenabled"); it != end) {
      level.fogEnabled = getBoolValue(it->second, &ok);
      if (!ok) {
         printf("ERROR: level '%s' is malformed: fog enabled must be a boolean (true/false).\n", path.c_str());
         exit(EXIT_FAILURE);
      }
   }
}
