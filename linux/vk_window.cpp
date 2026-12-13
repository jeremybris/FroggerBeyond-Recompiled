// Linux: the SDL window's Vulkan surface and size
#include "vk_window.h"

#include <SDL3/SDL.h>
#include <SDL3/SDL_vulkan.h>

#include "app/app.h"
#include "core/log.h"

namespace plat {

std::vector<const char*> VkSurfaceExtensions() {
    uint32_t n = 0;
    const char* const* names = SDL_Vulkan_GetInstanceExtensions(&n);
    return names ? std::vector<const char*>(names, names + n) : std::vector<const char*>();
}

bool VkCreateSurface(VkInstance instance, VkSurfaceKHR* surface) {
    if (SDL_Vulkan_CreateSurface(static_cast<SDL_Window*>(app::Window()), instance, nullptr, surface)) return true;
    LOGE("vulkan: SDL_Vulkan_CreateSurface: %s", SDL_GetError());
    return false;
}

void WindowPixels(int& width, int& height) {
    width = height = 0;
    if (auto* w = static_cast<SDL_Window*>(app::Window())) SDL_GetWindowSizeInPixels(w, &width, &height);
}

bool WindowAlive() { return app::Window() != nullptr && app::ExitingWith() < 0; }

}  // namespace plat
