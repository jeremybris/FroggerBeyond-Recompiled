#pragma once
// Linux: the game window's Vulkan surface, for runtime/gpu/vk.cpp (linux/vk_window.cpp)
#include <vector>

#include "gpu/vk_loader.h"

namespace plat {
std::vector<const char*> VkSurfaceExtensions();            // the instance extensions the window's surface needs
bool VkCreateSurface(VkInstance instance, VkSurfaceKHR* surface);
void WindowPixels(int& width, int& height);                  // the window's size in pixels
bool WindowAlive();
}  // namespace plat
