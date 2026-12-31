#pragma once
#include <string>

// Full path to a file in the assets/ folder next to the executable, so the
// game works no matter which directory it is started from.
std::string assetPath(const std::string& fileName);
