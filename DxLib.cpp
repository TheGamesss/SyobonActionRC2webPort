#include "DxLib.h"

SDL_Joystick* joystick = NULL;
SDL_Surface *screen = NULL;
TTF_Font *font[FONT_MAX];
bool sound = true;

namespace {
SDL_Window *window = NULL;
SDL_Renderer *renderer = NULL;
SDL_Texture *frameTexture = NULL;
bool keysHeld[SDL_NUM_SCANCODES];
bool anyKeyPressedThisFrame = false;
bool ex = false;

byte fontsize = 0;
byte fontType = DX_FONTTYPE_NORMAL;

void SetKeyState(SDL_Keycode key, bool pressed)
{
    const SDL_Scancode scancode = SDL_GetScancodeFromKey(key);
    if (scancode >= 0 && scancode < SDL_NUM_SCANCODES) {
        keysHeld[scancode] = pressed;
    }
}

bool GetKeyState(SDL_Keycode key)
{
    const SDL_Scancode scancode = SDL_GetScancodeFromKey(key);
    if (scancode < 0 || scancode >= SDL_NUM_SCANCODES) {
        return false;
    }
    return keysHeld[scancode];
}
} // namespace

void deinit();

int DxLib_Init()
{
    setlocale(LC_CTYPE, "");

    const Uint32 initFlags =
        SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_EVENTS | SDL_INIT_JOYSTICK | SDL_INIT_TIMER;
    if (SDL_Init(initFlags) < 0) {
        fprintf(stderr, "Unable to init SDL: %s\n", SDL_GetError());
        return -1;
    }

#ifdef __EMSCRIPTEN__
    SDL_SetHint(SDL_HINT_EMSCRIPTEN_KEYBOARD_ELEMENT, "#canvas");
#endif

    window = SDL_CreateWindow("Syobon Action (しょぼんのアクション)",
                              SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                              480, 420, 0);
    if (window == NULL) {
        fprintf(stderr, "Unable to create SDL window: %s\n", SDL_GetError());
        SDL_Quit();
        return -1;
    }

    renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
    if (renderer == NULL) {
        renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_SOFTWARE);
    }
    if (renderer == NULL) {
        fprintf(stderr, "Unable to create SDL renderer: %s\n", SDL_GetError());
        SDL_DestroyWindow(window);
        window = NULL;
        SDL_Quit();
        return -1;
    }

    frameTexture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888,
                                     SDL_TEXTUREACCESS_STREAMING, 480, 420);
    if (frameTexture == NULL) {
        fprintf(stderr, "Unable to create SDL frame texture: %s\n", SDL_GetError());
        SDL_DestroyRenderer(renderer);
        renderer = NULL;
        SDL_DestroyWindow(window);
        window = NULL;
        SDL_Quit();
        return -1;
    }

    screen = SDL_CreateRGBSurfaceWithFormat(0, 480, 420, 32, SDL_PIXELFORMAT_ARGB8888);
    if (screen == NULL) {
        fprintf(stderr, "Unable to create SDL framebuffer surface: %s\n", SDL_GetError());
        SDL_DestroyTexture(frameTexture);
        frameTexture = NULL;
        SDL_DestroyRenderer(renderer);
        renderer = NULL;
        SDL_DestroyWindow(window);
        window = NULL;
        SDL_Quit();
        return -1;
    }

    SDL_ShowCursor(SDL_DISABLE);

    if ((IMG_Init(IMG_INIT_PNG) & IMG_INIT_PNG) != IMG_INIT_PNG) {
        fprintf(stderr, "Unable to init SDL_image: %s\n", IMG_GetError());
        SDL_DestroyWindow(window);
        window = NULL;
        SDL_Quit();
        return -1;
    }

    if (TTF_Init() == -1) {
        fprintf(stderr, "Unable to init SDL_ttf: %s\n", TTF_GetError());
        IMG_Quit();
        SDL_DestroyWindow(window);
        window = NULL;
        SDL_Quit();
        return -1;
    }

    if (sound) {
        const int mixerFlags = MIX_INIT_OGG;
        if (Mix_OpenAudio(22050, AUDIO_S16SYS, 4, 1024) == 0) {
            if ((Mix_Init(mixerFlags) & mixerFlags) != mixerFlags) {
                fprintf(stderr, "Unable to init SDL_mixer OGG support: %s\n", Mix_GetError());
                Mix_CloseAudio();
                sound = false;
            } else {
                Mix_AllocateChannels(16);
            }
        } else {
            fprintf(stderr, "Unable to init SDL_mixer: %s\n", Mix_GetError());
            sound = false;
        }
    }

    if (SDL_NumJoysticks() > 0) {
        joystick = SDL_JoystickOpen(0);
    }

    for (int i = 0; i < SDL_NUM_SCANCODES; ++i) {
        keysHeld[i] = false;
    }
    for (int i = 0; i < FONT_MAX; ++i) {
        font[i] = NULL;
    }

    anyKeyPressedThisFrame = false;
    ex = false;
    srand((unsigned int)time(NULL));

#ifndef __EMSCRIPTEN__
    atexit(deinit);
#endif

    return 0;
}

void ScreenFlip()
{
    if (renderer != NULL && frameTexture != NULL && screen != NULL) {
        SDL_UpdateTexture(frameTexture, NULL, screen->pixels, screen->pitch);
        SDL_RenderClear(renderer);
        SDL_RenderCopy(renderer, frameTexture, NULL, NULL);
        SDL_RenderPresent(renderer);
    }
}

void SetFontSize(byte size)
{
    if (size >= FONT_MAX) {
        fprintf(stderr, "Requested font size %u exceeds FONT_MAX\n", size);
        exit(1);
    }

    fontsize = size;
    if (font[size] == NULL) {
        font[size] = TTF_OpenFont("res/sazanami-gothic.ttf", size);
        if (font[size] == NULL) {
            fprintf(stderr, "Unable to load font: %s\n", TTF_GetError());
            exit(1);
        }
    }
}

void ChangeFontType(byte type)
{
    fontType = type;
}

void DrawString(int a, int b, const char *x, Uint32 c)
{
    SDL_Color color = {
        (Uint8)(c >> 16),
        (Uint8)(c >> 8),
        (Uint8)c,
        255
    };
    SDL_Surface *rendered = TTF_RenderUTF8_Solid(font[fontsize], x, color);
    if (rendered == NULL) {
        fprintf(stderr, "Unable to render text: %s\n", TTF_GetError());
        return;
    }

    if (fontType == DX_FONTTYPE_EDGE) {
        SDL_Color blk = { 0, 0, 0, 255 };
        SDL_Surface *shadow = TTF_RenderUTF8_Solid(font[fontsize], x, blk);
        if (shadow != NULL) {
            DrawGraphZ(a - 1, b - 1, shadow);
            DrawGraphZ(a,     b - 1, shadow);
            DrawGraphZ(a + 1, b - 1, shadow);
            DrawGraphZ(a - 1, b,     shadow);
            DrawGraphZ(a + 1, b,     shadow);
            DrawGraphZ(a - 1, b + 1, shadow);
            DrawGraphZ(a,     b + 1, shadow);
            DrawGraphZ(a + 1, b + 1, shadow);
            SDL_FreeSurface(shadow);
        }
    }

    DrawGraphZ(a, b, rendered);
    SDL_FreeSurface(rendered);
}

void DrawFormatString(int a, int b, Uint32 color, const char *str, ...)
{
    char buffer[2048];
    va_list args;

    va_start(args, str);
    vsnprintf(buffer, sizeof(buffer), str, args);
    va_end(args);

    DrawString(a, b, buffer, color);
}

void UpdateKeys()
{
    anyKeyPressedThisFrame = false;

    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        switch (event.type) {
        case SDL_KEYDOWN:
            SetKeyState(event.key.keysym.sym, true);
            if (event.key.repeat == 0) {
                anyKeyPressedThisFrame = true;
            }
            break;
        case SDL_KEYUP:
            SetKeyState(event.key.keysym.sym, false);
            break;
        case SDL_JOYAXISMOTION:
            if (joystick != NULL &&
                event.jaxis.which == SDL_JoystickInstanceID(joystick)) {
                if (event.jaxis.axis == JOYSTICK_XAXIS) {
                    if (event.jaxis.value < -8000) {
                        SetKeyState(SDLK_LEFT, true);
                        SetKeyState(SDLK_RIGHT, false);
                    } else if (event.jaxis.value > 8000) {
                        SetKeyState(SDLK_LEFT, false);
                        SetKeyState(SDLK_RIGHT, true);
                    } else {
                        SetKeyState(SDLK_LEFT, false);
                        SetKeyState(SDLK_RIGHT, false);
                    }
                } else if (event.jaxis.axis == JOYSTICK_YAXIS) {
                    if (event.jaxis.value < -8000) {
                        SetKeyState(SDLK_UP, true);
                        SetKeyState(SDLK_DOWN, false);
                    } else if (event.jaxis.value > 8000) {
                        SetKeyState(SDLK_UP, false);
                        SetKeyState(SDLK_DOWN, true);
                    } else {
                        SetKeyState(SDLK_UP, false);
                        SetKeyState(SDLK_DOWN, false);
                    }
                }
            }
            break;
        case SDL_QUIT:
            ex = true;
            break;
        default:
            break;
        }
    }
}

byte ProcessMessage()
{
    return ex ? TRUE : FALSE;
}

byte CheckHitKey(int key)
{
    if (key == SDLK_z && GetKeyState(SDLK_SEMICOLON)) {
        return TRUE;
    }
    return GetKeyState((SDL_Keycode)key) ? TRUE : FALSE;
}

byte WaitKey()
{
    SDL_Event event;
    while (SDL_WaitEvent(&event)) {
        if (event.type == SDL_KEYDOWN) {
            SetKeyState(event.key.keysym.sym, true);
            if (event.key.repeat == 0) {
                return (byte)event.key.keysym.sym;
            }
        } else if (event.type == SDL_KEYUP) {
            SetKeyState(event.key.keysym.sym, false);
        } else if (event.type == SDL_QUIT) {
            ex = true;
            return 0;
        }
    }
    return 0;
}

byte WasAnyKeyPressed()
{
    return anyKeyPressedThisFrame ? TRUE : FALSE;
}

void DrawGraphZ(int a, int b, SDL_Surface * mx)
{
    if (mx != NULL) {
        SDL_Rect offset;
        offset.x = a;
        offset.y = b;
        offset.w = 0;
        offset.h = 0;
        SDL_BlitSurface(mx, NULL, screen, &offset);
    }
}

void DrawTurnGraphZ(int a, int b, SDL_Surface * mx)
{
    if (mx != NULL) {
        SDL_Rect offset;
        offset.x = a;
        offset.y = b;
        offset.w = 0;
        offset.h = 0;

        SDL_Surface *flipped = zoomSurface(mx, -1, 1, 0);
        if (flipped != NULL) {
            SDL_SetColorKey(flipped, SDL_TRUE,
                            SDL_MapRGB(flipped->format, 9 * 16 + 9, 255, 255));
            SDL_BlitSurface(flipped, NULL, screen, &offset);
            SDL_FreeSurface(flipped);
        }
    }
}

void DrawVertTurnGraph(int a, int b, SDL_Surface * mx)
{
    if (mx != NULL) {
        SDL_Rect offset;
        offset.x = a - mx->w / 2;
        offset.y = b - mx->h / 2;
        offset.w = 0;
        offset.h = 0;

        SDL_Surface *flipped = rotozoomSurface(mx, 180, 1, 0);
        if (flipped != NULL) {
            SDL_SetColorKey(flipped, SDL_TRUE,
                            SDL_MapRGB(flipped->format, 9 * 16 + 9, 255, 255));
            SDL_BlitSurface(flipped, NULL, screen, &offset);
            SDL_FreeSurface(flipped);
        }
    }
}

SDL_Surface *DerivationGraph(int srcx, int srcy, int width, int height,
                             SDL_Surface * src)
{
    SDL_Surface *img =
        SDL_CreateRGBSurfaceWithFormat(0, width, height,
                                       screen->format->BitsPerPixel,
                                       screen->format->format);
    if (img == NULL) {
        fprintf(stderr, "Unable to create derived surface: %s\n", SDL_GetError());
        exit(1);
    }

    SDL_Rect offset;
    offset.x = srcx;
    offset.y = srcy;
    offset.w = width;
    offset.h = height;

    SDL_BlitSurface(src, &offset, img, NULL);
    SDL_SetColorKey(img, SDL_TRUE,
                    SDL_MapRGB(img->format, 9 * 16 + 9, 255, 255));
    return img;
}

SDL_Surface *LoadGraph(const char *filename)
{
    SDL_Surface *loaded = IMG_Load(filename);
    if (loaded == NULL) {
        fprintf(stderr, "Error: Unable to load %s: %s\n", filename, IMG_GetError());
        exit(1);
    }

    SDL_Surface *image = SDL_ConvertSurface(loaded, screen->format, 0);
    SDL_FreeSurface(loaded);
    if (image == NULL) {
        fprintf(stderr, "Error: Unable to optimize %s: %s\n", filename, SDL_GetError());
        exit(1);
    }

    SDL_SetColorKey(image, SDL_TRUE,
                    SDL_MapRGB(image->format, 9 * 16 + 9, 255, 255));
    return image;
}

void PlaySoundMem(Mix_Chunk* s, int l)
{
    if (sound && s != NULL) {
        Mix_PlayChannel(-1, s, l);
    }
}

Mix_Chunk* LoadSoundMem(const char* f)
{
    if (!sound) {
        return NULL;
    }

    Mix_Chunk* s = Mix_LoadWAV(f);
    if (s != NULL) {
        return s;
    }
    fprintf(stderr, "Error: Unable to load sound %s: %s\n", f, Mix_GetError());
    return NULL;
}

Mix_Music* LoadMusicMem(const char* f)
{
    if (!sound) {
        return NULL;
    }

    Mix_Music* m = Mix_LoadMUS(f);
    if (m != NULL) {
        return m;
    }
    fprintf(stderr, "Error: Unable to load music %s: %s\n", f, Mix_GetError());
    return NULL;
}
