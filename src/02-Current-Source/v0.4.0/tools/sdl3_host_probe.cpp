#include <SDL3/SDL.h>

#include <cstdio>

int main()
{
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) {
        std::fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        return 1;
    }

    SDL_Window* window = SDL_CreateWindow(
        "Potreby — SDL3 native host probe",
        1280,
        720,
        SDL_WINDOW_RESIZABLE);
    if (window == nullptr) {
        std::fprintf(stderr, "SDL_CreateWindow failed: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    std::printf("SDL3 video/gamepad host probe started. Press Escape or close the window.\n");
    bool running = true;
    while (running) {
        SDL_Event event{};
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT) {
                running = false;
            } else if (event.type == SDL_EVENT_KEY_DOWN &&
                       event.key.key == SDLK_ESCAPE &&
                       event.key.repeat == false) {
                running = false;
            }
        }
        SDL_Delay(8);
    }

    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
