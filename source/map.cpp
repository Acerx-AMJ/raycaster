#include "map.hpp"
#include <cstdio>
#include <cstdlib>

RaycasterImage loadRaycasterImage(const char *path, int width, int height, bool directional) {
   Image image = LoadImage(path);

   // could not load the image
   if (!IsImageValid(image)) {
      printf("ERROR: image '%s' is malformed or does not exist.\n", path);
      exit(EXIT_FAILURE);
   }

   const int realWidth = (width == SIZE_AUTO ? image.width : width);
   const int realHeight = (height == SIZE_AUTO ? image.height : height);

   // don't allow negative texture sizes
   if (realWidth <= 0 || realHeight <= 0) {
      printf("ERROR: texture's '%s' width (%d) and/or height (%d) is invalid. They both should be non-zero.\n", path, realWidth, realHeight);
      exit(EXIT_FAILURE);
   }
   return {image, realWidth, realHeight, directional};
}
