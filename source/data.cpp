#include "data.hpp"
#include <SRU/file.hpp>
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
      printf("ERROR: texture's '%s' width (%d) and/or height (%d) is invalid. They both should be non-zero.\n", path, realWidth, realHeight);
      exit(EXIT_FAILURE);
   }
   return {image, realWidth, realHeight, directional, sprite};
}

// load all textures

void loadImages() {
   std::error_code ec;
   if (!std::filesystem::exists("data/textures") || ec.value()) {
      printf("ERROR: file 'data/textures' could not be loaded.\n");
      exit(EXIT_FAILURE);
   }

   std::vector<Header> headers = getHeadersFromConfig("data/textures");
   for (const Header &header: headers) {
      std::string src;
      int directionalSize = 0;
      bool isSprite = false;
      bool isDirectional = false;
      bool ok = true;
      
      for (const auto &[field, value]: header.lines) {
         if (field == "src") {
            src = TextFormat("assets/%s.png", value.c_str());
            if (!std::filesystem::exists(src, ec) || ec.value()) {
               printf("ERROR: file 'data/textures' is malformed. Texture '%s' does not exist.\n", src.c_str());
               exit(EXIT_FAILURE);
            }
         }
         else if (field == "sprite") {
            isSprite = getBoolValue(value, &ok);
            if (!ok) {
               printf("ERROR: file 'data/textures' is malformed. Expected field 'sprite' to be a boolean.\n");
               exit(EXIT_FAILURE);
            }
         }
         else if (field == "directional") {
            directionalSize = getIntValue(value, &ok);
            isDirectional = true;
            if (!ok) {
               printf("ERROR: file 'data/textures' is malformed. Expected field 'directional' to be an integer.\n");
               exit(EXIT_FAILURE);
            }
         }
         else {
            printf("WARNING: file 'data/textures' is malformed. Field '%s' is not a valid field.\n", field.c_str());
         }
      }
      images.push_back(loadRaycasterImage(src.c_str(), directionalSize, isDirectional, isSprite));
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

Level loadLevel(const std::string &name) {
   Level level;
   level.width = 24;
   level.height = 24;
   level.floor = 3;
   level.ceiling = 6;
   level.map = {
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
   level.sprites = {
      // green lights
      {20.5, 11.5, 10},
      {18.5,4.5, 10},
      {10.0,4.5, 10},
      {10.0,12.5,10},
      {3.5, 6.5, 10},
      {3.5, 20.5,10},
      {3.5, 14.5,10},
      {14.5,20.5,10},

      // pillars
      {18.5, 10.5, 9},
      {18.5, 11.5, 9},
      {18.5, 12.5, 9},
      {22.5, 11.5, 11},

      // barrels
      {21.5, 1.5, 8},
      {15.5, 1.5, 8},
      {16.0, 1.8, 8},
      {16.2, 1.2, 8},
      {3.5,  2.5, 8},
      {9.5, 15.5, 8},
      {10.0, 15.1,8},
      {10.5, 15.8,8},
   };
   return level;
}
