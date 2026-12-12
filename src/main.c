#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <mmsystem.h>
#include <math.h>
#include <stdbool.h>
#include <time.h>
#include "renderer.h"

#define AUDIO_VOLUME 125
#define MAX_SPRITES 255
#define MAP_VERSION 1
#define FILENAME "assets\\level.gmap"

#ifndef defDEBUG
    #define defDEBUG FALSE
#endif

bool AnomalyActive = false;
int AnomalyValue = 0;
static ULONGLONG anomalyStartMs = 0;
static bool anomalyAudioPlaying = false;

// Target coordinates in world units (e.g., tile (10, 10))
#define EVENT_MIN_X (10.0f * TILE_SIZE)
#define EVENT_MAX_X (11.0f * TILE_SIZE)
#define EVENT_MIN_Y (10.0f * TILE_SIZE)
#define EVENT_MAX_Y (11.0f * TILE_SIZE)
#define ANOMALY_DURATION_MS 40000ULL

static void ResetAnomalyState(void) {
    AnomalyActive = false;
    AnomalyValue = 0;
    anomalyAudioPlaying = false;
}

int W_WIDTH = 960;
int W_HEIGHT = 540;
int clientWidth = 0;
int clientHeight = 0;
const int TILE_SIZE = 50;
bool STRETCH = TRUE;
bool isFocused = false;
bool isCursorHidden = false;
bool DEBUG = defDEBUG;
bool HIDE_CURSOR = FALSE;
int random = 0;

typedef struct {
    float x, y;          // World coordinates
    uint32_t *texture;   // Pointer to its BMP texture
    bool active;
    uint8_t type;            // 0 = Skull, 1 = Item, etc.
} Sprite;

typedef struct {
    float speed, currentSpeed, acceleration, maxAcceleration, accelerationGrowth, decelerationRate, dirY, dirX;
} Movement;

typedef struct {
    float x, y, stX, stY;
    float angle;
    Movement movement;
} Player;

typedef struct {
    uint8_t tile;
    bool isDeadly : 1;
    bool isLevelTransition : 1;
    bool isDoor : 1;
    bool pad3 : 1;
    bool pad4 : 1;
    bool pad5 : 1;
    bool pad6 : 1;
    bool pad7 : 1;
} MapTile;

typedef struct {
    uint8_t version;
    uint8_t width;
    uint8_t height;
    uint8_t total_levels;
    uint32_t pad;
} MapHeader;

typedef struct {
    uint16_t x, y;
    uint8_t sym;
} Object;

typedef struct {
    bool isColliding : 1;
    bool isDeadly : 1;
    bool isLevelTransition : 1;
    bool isDoor : 1;
    bool pad1 : 1;
    bool pad2 : 1;
    bool pad3 : 1;
    bool pad4 : 1;
} Collision;

uint8_t mapWidth = 0;
uint8_t mapHeight = 0;
size_t totalTiles = 0;
uint8_t total_levels = 0;
uint8_t LevelIndex = 0;

HBITMAP g_memBitmap = NULL;
HDC     g_memDC = NULL;
void*   g_pBits = NULL;
int     g_bufferWidth = 0;
int     g_bufferHeight = 0;

uint32_t *wallTexture = NULL;
uint32_t *BrickwallTexture = NULL;
uint32_t *VentTexture = NULL;
uint32_t *FloorTexture = NULL;
uint32_t *CeilingTexture = NULL;
uint32_t *ElevatorTexture = NULL;
uint32_t *DoorTexture = NULL;
uint32_t *WallEyesTexture = NULL;
uint32_t *FleshTexture = NULL;

uint32_t *SkullTexture = NULL;

Sprite sprites[MAX_SPRITES];
uint8_t spriteCount = 0;

MapTile *ActiveMap = NULL;

Collision coll = {NULL};

bool Death = false;
bool Sprint = false;

Player player = {
    .x = 3.0f * TILE_SIZE,
    .y = 2.0f * TILE_SIZE,
    .stX = 3.0f * TILE_SIZE,
    .stY = 2.0f * TILE_SIZE,
    .movement = {
        .speed = 0.5f,
        .acceleration = 1.0f,
        .accelerationGrowth = 0.04f,
        .maxAcceleration = 2.0f,
        .decelerationRate = 0.05f,
        .dirX = 0.0f,
        .dirY = 0.0f
    }
};

uint32_t *LoadTextureFile(const char *filename) {
    FILE *f = fopen(filename, "rb");
    if (!f) {
        perror("Failed to open file!");
        return NULL;
    }

    unsigned char header[54];
    if (fread(header, 1, 54, f) != 54) {
        perror("Not a valid BMP");
        fclose(f);
        return NULL;
    }

    int width = *(int *)&header[18];
    int height = *(int *)&header[22];
    int bpp = *(short *)&header[28];
    int offset = *(int *)&header[10];

    fseek(f, offset, SEEK_SET);

    uint32_t *texture = malloc((width * height) * sizeof(uint32_t));
    if (!texture) {
        perror("Malloc failed");
        fclose(f);
        return NULL;
    }

    int row_stride = ((width * (bpp / 8) + 3) / 4) * 4;
    unsigned char *row_buffer = malloc(row_stride);

    for (int y = height - 1; y >= 0; y--) {
        fread(row_buffer, 1, row_stride, f);
        for (int x = 0; x < width; x++) {
            int index = x * (bpp / 8);
            
            unsigned char b = row_buffer[index + 0];
            unsigned char g = row_buffer[index + 1];
            unsigned char r = row_buffer[index + 2];
            unsigned char a = (bpp == 32) ? row_buffer[index + 3] : 255;

            texture[y * (width) + x] = ((uint32_t)a << 24)       | 
                                            ((uint32_t)r << 16)  | 
                                            ((uint32_t)g << 8)   | 
                                            ((uint32_t)b);
        }
    }

    free(row_buffer);
    fclose(f);
    return texture;
}

bool LoadMapFromFile(const char *filename, uint16_t level_index, MapTile **dest_buffer) {

    if (!filename || !dest_buffer) {
        return false;
    }

    FILE *fp = fopen(filename, "rb");
    if (!fp) {
        perror("Failed to open map file");
        return false;
    }

    MapHeader header;
    if (fread(&header, sizeof(MapHeader), 1, fp) != 1) {
        fclose(fp);
        return false;
    }

    if (header.version != MAP_VERSION) {
        fprintf(stderr, "Map version mismatch!");
        fclose(fp);
        return false;
    }
    if (header.width == 0 || header.height == 0) {
        fprintf(stderr, "Invalid map dimensions: %ux%u\n", header.width, header.height);
        fclose(fp);
        return false;
    }

    if (level_index >= header.total_levels) {
        fprintf(stderr, "Level %u out of bounds (Max: %u)\n", level_index, header.total_levels - 1);
        fclose(fp);
        return false;
    }

    // Set global dimensions from file header
    mapWidth = header.width;
    mapHeight = header.height;
    total_levels = header.total_levels;
    size_t totalTiles = (size_t)mapWidth * mapHeight;

    long offset = (long)sizeof(MapHeader) + (long)(level_index * totalTiles * sizeof(MapTile));
    if (fseek(fp, offset, SEEK_SET) != 0) {
        fclose(fp);
        return false;
    }

    *dest_buffer = malloc(totalTiles * sizeof(MapTile));
    if (!(*dest_buffer)) {
        perror("Failed to allocate destination map buffer");
        fclose(fp);
        return false;
    }

    size_t read_count = fread(*dest_buffer, sizeof(MapTile), totalTiles, fp);
    fclose(fp);

    if (read_count != totalTiles) {
        free(*dest_buffer);
        *dest_buffer = NULL;
        return false;
    }

    return true;
}

void UnloadMap() {
    if (wallTexture) { free(wallTexture); wallTexture = NULL; }
    if (BrickwallTexture) { free(BrickwallTexture); BrickwallTexture = NULL; }
    if (VentTexture) { free(VentTexture); VentTexture = NULL; }
    if (FloorTexture) { free(FloorTexture); FloorTexture = NULL; }
    if (CeilingTexture) { free(CeilingTexture); CeilingTexture = NULL; }
    if (ElevatorTexture) { free(ElevatorTexture); ElevatorTexture = NULL; }
    if (DoorTexture) { free(DoorTexture); DoorTexture = NULL; }
    if (WallEyesTexture) { free(WallEyesTexture); WallEyesTexture = NULL; }
    if (FleshTexture) { free(FleshTexture); FleshTexture = NULL; }
    if (SkullTexture) { free(SkullTexture); SkullTexture = NULL; }


    if (ActiveMap) {
        free(ActiveMap);
        ActiveMap = NULL;
    }
}

void InitSprites(float worldX, float worldY, uint8_t type, uint32_t *texture) {
    if (spriteCount < MAX_SPRITES) {
        sprites[spriteCount].x = worldX * TILE_SIZE;
        sprites[spriteCount].y = worldY * TILE_SIZE;
        sprites[spriteCount].texture = texture;
        sprites[spriteCount].active = true;
        sprites[spriteCount].type = type; 
        spriteCount++;
    }
}

bool InitMap(uint8_t levelIndex) {
    if (levelIndex > total_levels) {
        perror("Invalid level index");
        return false;
    }

    UnloadMap();
    if (!LoadMapFromFile(FILENAME, levelIndex, &ActiveMap)) {
        return false;
    }

    wallTexture = LoadTextureFile("assets\\wall.bmp");
    BrickwallTexture = LoadTextureFile("assets\\brick_wall.bmp");
    VentTexture = LoadTextureFile("assets\\vent.bmp");
    FloorTexture = LoadTextureFile("assets\\floor.bmp");
    CeilingTexture = LoadTextureFile("assets\\ceiling.bmp");
    SkullTexture = LoadTextureFile("assets\\skull.bmp");
    ElevatorTexture = LoadTextureFile("assets\\elevator.bmp");
    WallEyesTexture = LoadTextureFile("assets\\wall_eyes.bmp");
    DoorTexture = LoadTextureFile("assets\\door.bmp");
    FleshTexture = LoadTextureFile("assets\\flesh_floor.bmp");

 //   InitSprites(2.0f, 4.0f, 0, SkullTexture);

    return true;
}

Collision isColliding(float x, float y, float r) {
    Collision fColl = {0};
    if (!ActiveMap || mapWidth == 0 || mapHeight == 0) return fColl;

    int left   = (int)floorf((x - r) / TILE_SIZE);
    int right  = (int)floorf((x + r) / TILE_SIZE);
    int top    = (int)floorf((y - r) / TILE_SIZE);
    int bottom = (int)floorf((y + r) / TILE_SIZE);

    if (left < 0) left = 0;
    if (right >= (int)mapWidth) right = (int)mapWidth - 1;
    if (top < 0) top = 0;
    if (bottom >= (int)mapHeight) bottom = (int)mapHeight - 1;

    int coords[4][2] = {{left, top}, {right, top}, {left, bottom}, {right, bottom}};
    for (int k = 0; k < 4; k++) {
        MapTile t = ActiveMap[coords[k][1] * mapWidth + coords[k][0]];
        if (t.tile > 1) fColl.isColliding = true;
        if (t.isDeadly) fColl.isDeadly = true;
        if (t.isLevelTransition) fColl.isLevelTransition = true;
        if (t.isDoor) fColl.isDoor = true;
    }
    return fColl;
}

void StopGameAudio(void);
void PlayGameAudio(const TCHAR* filePath, int volumeLevel);


bool IsGameStarted = false;

void UpdateGame(void) {

    player.movement.dirX = 0.0f;
    player.movement.dirY = 0.0f;

    float forward = 0.0f;
    float strafe  = 0.0f;
    float rotSpeed = 0.05f;

    static bool hasStartedAudio = false;
    /*
    if (IsGameStarted && !hasStartedAudio) {
        StopGameAudio();
        PlayGameAudio("assets\\backround.mp3", AUDIO_VOLUME);
        hasStartedAudio = true;
    }
    */

    if (DEBUG) {
        if (GetAsyncKeyState('M') & 0x8000) IsGameStarted = true;
    }

    if (IsGameStarted) {
        if (!Death) {
            if(DEBUG) {
                if (GetAsyncKeyState('0') & 0x8000) InitMap(LevelIndex = 0);
                if (GetAsyncKeyState('1') & 0x8000) InitMap(LevelIndex = 1);
                if (GetAsyncKeyState('2') & 0x8000) InitMap(LevelIndex = 2);
                if (GetAsyncKeyState('3') & 0x8000) InitMap(LevelIndex = 3);
                if (GetAsyncKeyState('4') & 0x8000) InitMap(LevelIndex = 4);
            }



            if (GetAsyncKeyState(VK_LEFT) & 0x8000)  player.angle -= rotSpeed;
            if (GetAsyncKeyState(VK_RIGHT) & 0x8000) player.angle += rotSpeed;

            if (GetAsyncKeyState('W') & 0x8000) forward += 1.0f;
            if (GetAsyncKeyState('S') & 0x8000) forward -= 1.0f;
            if (GetAsyncKeyState('D') & 0x8000) strafe  += 1.0f;
            if (GetAsyncKeyState('A') & 0x8000) strafe  -= 1.0f;

            Sprint = (GetAsyncKeyState(VK_SHIFT) & 0x8000) ? true : false;
            if (Sprint) { player.movement.maxAcceleration = 2.2f; player.movement.accelerationGrowth = 0.045f; player.movement.speed = 0.6f;}
            if (!Sprint) { player.movement.maxAcceleration = 2.0f; player.movement.accelerationGrowth = 0.04f; player.movement.speed = 0.5f;}
        }

        if (forward != 0.0f && strafe != 0.0f) {
        forward *= 0.7071f;
        strafe  *= 0.7071f;
        }

        player.movement.dirX = forward;
        player.movement.dirY = strafe;

        BOOL isMoving = (player.movement.dirX != 0.0f || player.movement.dirY != 0.0f);

        if (isMoving) {
            if (player.movement.acceleration < player.movement.maxAcceleration) {
                player.movement.acceleration += player.movement.accelerationGrowth;
                if (player.movement.acceleration > player.movement.maxAcceleration) {
                    player.movement.acceleration = player.movement.maxAcceleration;
                }
            }
        } else {
            if (player.movement.acceleration > 1.0f) {
                player.movement.acceleration -= player.movement.decelerationRate;
                if (player.movement.acceleration < 1.0f) {
                    player.movement.acceleration = 1.0f;
                }
            }
        }


        player.movement.currentSpeed = player.movement.speed * (player.movement.acceleration * player.movement.acceleration);

        float cosA = cosf(player.angle);
        float sinA = sinf(player.angle);

        float moveDeltaX = (cosA * forward - sinA * strafe) * player.movement.currentSpeed;
        float moveDeltaY = (sinA * forward + cosA * strafe) * player.movement.currentSpeed;
        
        float radius = 7.0f;

        float newX = player.x + moveDeltaX;
        float newY = player.y + moveDeltaY;

bool inEventZone = (player.x >= EVENT_MIN_X && player.x <= EVENT_MAX_X && player.y >= EVENT_MIN_Y && player.y <= EVENT_MAX_Y);

        if (inEventZone && !AnomalyActive && !Death) {
            AnomalyActive = true;
            AnomalyValue = 1;
            anomalyStartMs = GetTickCount64();
            StopGameAudio();
            PlayGameAudio("assets\\scream.mp3", AUDIO_VOLUME);
            anomalyAudioPlaying = true;
        }

        if (AnomalyActive && !Death) {
            ULONGLONG elapsed = GetTickCount64() - anomalyStartMs;

            if (elapsed >= ANOMALY_DURATION_MS) {
                ResetAnomalyState();
                StopGameAudio();
                PlayGameAudio("assets\\backround.mp3", AUDIO_VOLUME);
            } else {
                bool playerMoving = (fabsf(forward) > 0.001f || fabsf(strafe) > 0.001f ||
                                   (GetAsyncKeyState(VK_LEFT) & 0x8000) ||
                                   (GetAsyncKeyState(VK_RIGHT) & 0x8000));
                if (!playerMoving) {
                    Death = true;
                    ResetAnomalyState();
                }
            }
        }

        // Collision
        if (moveDeltaX != 0.0f || moveDeltaY != 0.0f) {
            // --- X-Axis Movement ---
            float oldX = player.x;
            player.x = newX;
            
            coll = isColliding(player.x, player.y, radius);
            if (coll.isDoor) coll.isColliding = false; // Doors don't block movement like solid walls
            
            if (coll.isColliding && !coll.isDoor) {
                player.x = oldX;
            }

            // --- Y-Axis Movement ---
            float oldY = player.y;
            player.y = newY;
            
            coll = isColliding(player.x, player.y, radius);
            if (coll.isColliding && !coll.isDoor) {
                player.y = oldY;
            }
            
            if (coll.isDeadly) Death = true;
            if (coll.isLevelTransition) InitMap(LevelIndex++);
        }
        
        

        float maxWorldX = ((float)(mapWidth * TILE_SIZE) - 1.0f);
        float maxWorldY = ((float)(mapHeight * TILE_SIZE) - 1.0f);

        if (player.x < 1.0f) player.x = 1.0f;
        else if (player.x > maxWorldX) player.x = maxWorldX;

        if (player.y < 1.0f) player.y = 1.0f;
        else if (player.y > maxWorldY) player.y = maxWorldY;

        if (Death) {
            static uint16_t counter = 0;
            // Counter uses time in frames passed, at a nominal 60FPS this equates to 2 seconds
            if (counter == 120) {
                player.x = player.stX;
                player.y = player.stY;
                InitMap(0);
                Death = false;
                counter = 0;
            }
            counter++;
        }


        static bool PAAudioTriggered = false;
        static bool StartPACounter = false;

        // 1. Handle the active 120-frame event (audio + movement check)
        if (StartPACounter) {
            static int PACounter = 0;
            static int moveCheckCounter = 0;

            if (PACounter >= ((uint16_t)rand() / 60.0f) + 200) {
                StopGameAudio();
                PlayGameAudio("assets\\backround.mp3", AUDIO_VOLUME);
                PAAudioTriggered = false;
                PACounter = 0;
                moveCheckCounter = 0;
                StartPACounter = false;
            } else {
                PACounter++;

                // Check player movement every 20 frames during the event
                if (moveCheckCounter >= 20) {
                    bool seen = (GetAsyncKeyState(VK_LEFT)  & 0x8000) ||
                                (GetAsyncKeyState(VK_RIGHT) & 0x8000) ||
                                (GetAsyncKeyState('W')      & 0x8000) ||
                                (GetAsyncKeyState('S')      & 0x8000) ||
                                (GetAsyncKeyState('D')      & 0x8000) ||
                                (GetAsyncKeyState('A')      & 0x8000);

                    if (seen) Death = true;
                    moveCheckCounter = 0;
                } else {
                    moveCheckCounter++;
                }
            }
        }

        // 2. Grace period after game starts
        static bool StartGrace = true;
        if (IsGameStarted && StartGrace) {
            static int graceCounter = 0;
            if (graceCounter >= 120) {
                StartGrace = false;
            } else {
                graceCounter++;
            }
        }

        // 3. Roll for the event (only when grace is over and event isn't already running)
        if (!StartGrace && !PAAudioTriggered) {
            static int rollCooldown = 0;
            if (rollCooldown >= 360) { // Only roll once every 60 frames (~1 second)
                rollCooldown = 0;
                if (rand() % 3 == 0) {
                    StopGameAudio();

                    PlayGameAudio("assets\\electricity.mp3", AUDIO_VOLUME);
                    PlayGameAudio("assets\\attack.mp3", AUDIO_VOLUME);
                    StartPACounter = true;
                    PAAudioTriggered = true;
                }
            } else {
                rollCooldown++;
            }
        }
    }
    static uint16_t StartCounter = 0;
    static bool CounterFinished = false;
    if (StartCounter == 4500) {
        IsGameStarted = true;
        CounterFinished = true;
    }
    if (!CounterFinished) StartCounter++;
}



void PlayGameAudio(const TCHAR* filePath, int volumeLevel) {
    TCHAR command[260];

    mciSendString(TEXT("close backgroundAudio"), NULL, 0, NULL);

    wsprintf(command, TEXT("open \"%s\" type mpegvideo alias backgroundAudio"), filePath);
    
    if (mciSendString(command, NULL, 0, NULL) != 0) {
        MessageBox(NULL, TEXT("Failed to open audio file!"), TEXT("Audio Error"), MB_OK | MB_ICONERROR);
        return;
    }

    TCHAR volCommand[64];
    wsprintf(volCommand, TEXT("setaudio backgroundAudio volume to %d"), volumeLevel);
    mciSendString(volCommand, NULL, 0, NULL);

    if (mciSendString(TEXT("play backgroundAudio repeat"), NULL, 0, NULL) != 0) {
        MessageBox(NULL, TEXT("Failed to play audio!"), TEXT("Audio Error"), MB_OK | MB_ICONERROR);
    }
}

void StopGameAudio(void) {
    mciSendString(TEXT("stop backgroundAudio"), NULL, 0, NULL);
    mciSendString(TEXT("close backgroundAudio"), NULL, 0, NULL);
}

void UpdateCursorState(void) {
    if (isFocused) {
        if (!isCursorHidden) {
            if (HIDE_CURSOR) {
            ShowCursor(FALSE);
            isCursorHidden = true;
            }
        }
    } else {
        if (isCursorHidden) {
            ShowCursor(TRUE);
            isCursorHidden = false;
        }
    }
}

void ResizeGameBuffer(HWND hwnd, int newWidth, int newHeight) {
    if (g_memBitmap) DeleteObject(g_memBitmap);
    if (g_memDC) DeleteDC(g_memDC);

    HDC hdc = GetDC(hwnd);
    g_memDC = CreateCompatibleDC(hdc);

    int renderWidth = STRETCH ? W_WIDTH : newWidth;
    int renderHeight = STRETCH ? W_HEIGHT : newHeight;

    g_bufferWidth = renderWidth;
    g_bufferHeight = renderHeight;

    BITMAPINFO bmi = {0};
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = renderWidth;
    bmi.bmiHeader.biHeight = -renderHeight;
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;

    g_memBitmap = CreateDIBSection(hdc, &bmi, DIB_RGB_COLORS, &g_pBits, NULL, 0);
    SelectObject(g_memDC, g_memBitmap);

    ReleaseDC(hwnd, hdc);
}

void drawText(const char *text, const char *font, uint8_t fontSize, float x, float y, bool center, HDC memDC, uint8_t tR, uint8_t tG, uint8_t tB, uint8_t bR, uint8_t bG, uint8_t bB, const int MODE) {
    SetTextColor(memDC, RGB(tR, tG, tB));
    SetBkColor(memDC, RGB(bR, bG, bB));
    SetBkMode(memDC, MODE);

    HFONT hFont = CreateFont(
        fontSize, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
    DEFAULT_CHARSET, OUT_OUTLINE_PRECIS, CLIP_DEFAULT_PRECIS,
    CLEARTYPE_QUALITY, VARIABLE_PITCH, font
    );
    HFONT hOldFont = (HFONT)SelectObject(memDC, hFont);

    if (center) {
    SIZE textSize;
    GetTextExtentPoint32(memDC, text, (int)strlen(text), &textSize);
    x = (W_WIDTH - textSize.cx) / 2;
    y = (W_HEIGHT - textSize.cy) / 2;
    }

    TextOut(memDC, x, y, text , strlen(text));
    SelectObject(memDC, hOldFont);
    DeleteObject(hFont);
}



LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    switch (uMsg) {
        case WM_DESTROY: {
            if (isCursorHidden) ShowCursor(TRUE);
            ClipCursor(NULL);
            StopGameAudio();
            PostQuitMessage(0);
            return 0;
        }
        case WM_ACTIVATE: {
            isFocused = (LOWORD(wParam) != WA_INACTIVE);
            UpdateCursorState();
            return 0;
        }
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);

            if (g_memDC && g_bufferWidth > 0 && g_bufferHeight > 0) {
                if (STRETCH) {
                    SetStretchBltMode(hdc, COLORONCOLOR);
                    StretchBlt(
                        hdc, 0, 0, clientWidth, clientHeight,
                        g_memDC, 0, 0, W_WIDTH, W_HEIGHT,
                        SRCCOPY
                    );
                } else {
                    BitBlt(
                        hdc, 0, 0, clientWidth, clientHeight,
                        g_memDC, 0, 0,
                        SRCCOPY
                    );
                }
            }
        EndPaint(hwnd, &ps);
        return 0;
        }
        case WM_SIZE:
            clientWidth = LOWORD(lParam);
            clientHeight = HIWORD(lParam);
            if (STRETCH) ResizeGameBuffer(hwnd, W_WIDTH, W_HEIGHT);
            if (!STRETCH) ResizeGameBuffer(hwnd, clientWidth, clientHeight);
            return 0;
        default:
            return DefWindowProc(hwnd, uMsg, wParam, lParam);
    }
}

int WINAPI WinMain (HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    if (strstr(lpCmdLine, "-s") != NULL) {
            STRETCH = FALSE;
    }

    if (strstr(lpCmdLine, "-d") != NULL) {
            DEBUG = TRUE;
    }

    if (strstr(lpCmdLine, "-c") != NULL) {
            HIDE_CURSOR = TRUE;
    }

    if (strstr(lpCmdLine, "--help") != NULL) {
        MessageBoxA(NULL, "--help -> Prints help\n-s -> STRETCH=FALSE\n-c -> HIDE_CURSOR=TRUE\n-d -> DEBUG=TRUE\n-w int -> W_WIDTH\n-h int -> W_HEIGHT", "Help", MB_OK | MB_ICONINFORMATION);
        return 0;
    }

    char *lpWWidth = strstr(lpCmdLine, "-w");
    if (lpWWidth != NULL) {
        sscanf(lpWWidth, "-w %d", &W_WIDTH);
    }

    char *lpWHeight = strstr(lpCmdLine, "-h");
    if (lpWHeight != NULL) {
        sscanf(lpWHeight, "-w %d", &W_WIDTH);
    }

    srand((unsigned int)time(NULL));

    PlayGameAudio("assets\\radio.mp3", AUDIO_VOLUME);
    if (!InitMap(0)) return 0;

    const char CLASS_NAME[] = "Game";

    WNDCLASSA wc = { 0 };
    wc.lpfnWndProc   = WindowProc;
    wc.hInstance     = hInstance;
    wc.lpszClassName = CLASS_NAME;
    wc.hCursor       = LoadCursor(NULL, IDC_ARROW);

    if (!RegisterClassA(&wc)) {
        return 0;
    }

    clientWidth = W_WIDTH;
    clientHeight = W_HEIGHT;
    
    DWORD style = WS_OVERLAPPEDWINDOW;
    RECT wr = { 0, 0, clientWidth, clientHeight };
    AdjustWindowRect(&wr, style, FALSE);

    HWND hwnd = CreateWindowExA(
        0,
        CLASS_NAME,
        "Game",
        style,
        CW_USEDEFAULT, CW_USEDEFAULT,
        wr.right - wr.left,
        wr.bottom - wr.top,
        NULL,
        NULL,
        hInstance,
        NULL
    );

    if (hwnd == NULL) {
        return 0;
    }

    if (STRETCH) ResizeGameBuffer(hwnd, W_WIDTH, W_HEIGHT);
    if (!STRETCH) ResizeGameBuffer(hwnd, clientWidth, clientHeight);

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    MSG msg = { 0 };
    while (msg.message != WM_QUIT) {
        if (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        } else {
            if (isFocused) {
                UpdateGame();
                if (g_pBits) {
                    if(IsGameStarted) render_game((DWORD*)g_pBits, g_bufferWidth, g_bufferHeight);
                    if (Death) {
                        drawText("YOU'RE DEAD!", "Terminal", 72, 0, 0, TRUE, g_memDC, 255, 0, 0, 0, 0, 0, OPAQUE);
                   }
                   if (!IsGameStarted) {
                        drawText("Welcome to Facility #3", "Terminal", 72, 0, 0, TRUE, g_memDC, 255, 255, 255, 0, 0, 0, OPAQUE);
                   }
                }
            }
            InvalidateRect(hwnd, NULL, FALSE);
            Sleep(20);
        }
    }
    return 0;
}