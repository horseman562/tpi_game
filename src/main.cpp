#define SDL_MAIN_HANDLED
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <tinyxml2.h>
#include <iostream>
#include <string>
#include <vector>
#include <sstream>

struct Tileset {
    int firstgid;
    int columns;
    SDL_Texture* texture;
    int tileWidth;
    int tileHeight;
};

struct Player {
    float x;
    float y;
    float speed;
    SDL_Texture* texture;
};

int main() {
    // Init SDL
    SDL_Init(SDL_INIT_VIDEO);
    IMG_Init(IMG_INIT_JPG | IMG_INIT_PNG);

    SDL_Window* window = SDL_CreateWindow("game_tpi", 100, 100, 800, 600, SDL_WINDOW_SHOWN);
    SDL_Renderer* renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);

    // Parse TMX
    tinyxml2::XMLDocument doc;
    doc.LoadFile("D:/game_tpi/tpi.tmx");

    tinyxml2::XMLElement* map = doc.FirstChildElement("map");
    int mapWidth   = map->IntAttribute("width");
    int mapHeight  = map->IntAttribute("height");
    int tileWidth  = map->IntAttribute("tilewidth");
    int tileHeight = map->IntAttribute("tileheight");

    // Load tilesets
    std::vector<Tileset> tilesets;
    for (auto* ts = map->FirstChildElement("tileset"); ts; ts = ts->NextSiblingElement("tileset")) {
        Tileset t;
        t.firstgid   = ts->IntAttribute("firstgid");
        t.columns    = ts->IntAttribute("columns");
        t.tileWidth  = ts->IntAttribute("tilewidth");
        t.tileHeight = ts->IntAttribute("tileheight");
        std::string src = ts->FirstChildElement("image")->Attribute("source");
        std::string fullpath = "D:/game_tpi/" + src;
        t.texture = IMG_LoadTexture(renderer, fullpath.c_str());
        tilesets.push_back(t);
    }

    // Load tile layer CSV
    std::string csv = map->FirstChildElement("layer")->FirstChildElement("data")->GetText();
    std::vector<int> tiles;
    std::stringstream ss(csv);
    std::string token;
    while (std::getline(ss, token, ',')) {
        try { tiles.push_back(std::stoi(token)); }
        catch (...) { tiles.push_back(0); }
    }

    Player player;
    player.x = 60 * tileWidth;
    player.y = 60 * tileHeight;
    player.speed = 3.0f;
    player.speed = 3.0f;
    player.texture = IMG_LoadTexture(renderer, "D:/game_tpi/image/craftpix-net-555940-free-base-4-direction-male-character-pixel-art/PNG/Unarmed/Without_shadow/Unarmed_Walk_without_shadow.png");

    if (!player.texture) std::cerr << "Player texture failed: " << IMG_GetError() << std::endl;
    else std::cout << "Player texture loaded OK" << std::endl;

    float zoom = 1.0f;
    float camX = player.x - 400.0f / zoom;
    float camY = player.y - 300.0f / zoom;

    // Game loop
    bool running = true;
    SDL_Event e;
    while (running) {
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) running = false;
            if (e.type == SDL_MOUSEWHEEL) {
                if (e.wheel.y > 0) zoom *= 1.1f;
                if (e.wheel.y < 0) zoom *= 0.9f;
                if (zoom < 0.05f) zoom = 0.05f;
                if (zoom > 3.0f)  zoom = 3.0f;
            }
        }

        float camSpeed = 8.0f / zoom;
        const Uint8* keys = SDL_GetKeyboardState(nullptr);
        // Camera move
        if (keys[SDL_SCANCODE_LEFT])  camX -= camSpeed;
        if (keys[SDL_SCANCODE_RIGHT]) camX += camSpeed;
        if (keys[SDL_SCANCODE_UP])    camY -= camSpeed;
        if (keys[SDL_SCANCODE_DOWN])  camY += camSpeed;

        // Player move
        if (keys[SDL_SCANCODE_W]) player.y -= player.speed;
        if (keys[SDL_SCANCODE_S]) player.y += player.speed;
        if (keys[SDL_SCANCODE_A]) player.x -= player.speed;
        if (keys[SDL_SCANCODE_D]) player.x += player.speed;

        // Camera follows player
        camX = player.x - 400.0f / zoom;
        camY = player.y - 300.0f / zoom;

        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderClear(renderer);

        for (int y = 0; y < mapHeight; y++) {
            for (int x = 0; x < mapWidth; x++) {
                int gid = tiles[y * mapWidth + x];
                if (gid == 0) continue;

                Tileset* ts = nullptr;
                for (int i = (int)tilesets.size() - 1; i >= 0; i--) {
                    if (gid >= tilesets[i].firstgid) {
                        ts = &tilesets[i];
                        break;
                    }
                }
                if (!ts) continue;

                int localId = gid - ts->firstgid;
                int srcX = (localId % ts->columns) * tileWidth;
                int srcY = (localId / ts->columns) * tileHeight;

                SDL_Rect src = { srcX, srcY, tileWidth, tileHeight };
                SDL_Rect dst = {
                    (int)((x * tileWidth  - camX) * zoom),
                    (int)((y * tileHeight - camY) * zoom),
                    (int)(tileWidth  * zoom),
                    (int)(tileHeight * zoom)
                };
                SDL_RenderCopy(renderer, ts->texture, &src, &dst);
            }
        }
        // Draw player
        SDL_Rect playerSrc = { 0, 0, 64, 64 };
        SDL_Rect playerDst = {
            (int)((player.x - camX) * zoom),
            (int)((player.y - camY) * zoom),
            (int)(64 * zoom),
            (int)(64 * zoom)
        };
        SDL_RenderCopy(renderer, player.texture, &playerSrc, &playerDst);
        SDL_RenderPresent(renderer);

        
    }

    for (auto& ts : tilesets) SDL_DestroyTexture(ts.texture);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    IMG_Quit();
    SDL_Quit();
    return 0;
}
