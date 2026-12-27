/* AppRecipes.GhostArms.asi 1.0.0: removes the faint second pair of arms around characters in the cutscenes of GTA San
 * Andreas with SA Proper Shaders 12-26 and its upscaler.
 *
 * Proper Shaders draws the motion of each character for the upscaler. The record of a character has space for 112
 * shader registers of bones, which is 36 bones. Many cutscene characters have more, for example 61. Proper Shaders then
 * records them without bones and draws their motion as a stiff body with the arms at the sides, so the upscaler blends
 * the wrong pixels there.
 *
 * We change the jump that is taken for too many bones, so that it leaves the function before the character is marked as
 * recorded in this frame. Proper Shaders draws no motion for a character without that mark, and the upscaler uses the
 * motion of the camera, as for the rest of the scene.
 *
 * AppRecipes.GhostArms.log, next to the .asi, says whether the change was made. */

#include <windows.h>
#include "plugin_log.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define PS_TIME_STAMP 0x6B201CEF
#define PS_IMAGE_SIZE 0x48D000
#define LIMIT_CHECK 0x902C3 /* cmp edi, 0x70; jg +0x1A, in the function at 0x900B0 that records a mesh */
#define JUMP_DISTANCE 4     /* offset of the distance of the jump in LIMIT_CHECK */
#define TO_THE_END 0x46     /* from the jump to the end of the function, 0x9030E */

static const uint8_t LIMIT_CHECK_CODE[] = {0x83, 0xFF, 0x70, 0x7F, 0x1A, 0x89, 0xBE, 0x94, 0x00, 0x00, 0x00};
static const uint8_t END_CODE[] = {0x5F, 0x5E, 0x5B, 0x8B, 0xE5, 0x5D, 0xC3};

static char g_log_path[MAX_PATH];

static void log_line(const char *format, ...) {
    va_list args;
    va_start(args, format);
    plugin_log_v(g_log_path, format, args);
    va_end(args);
}

static int install(uint8_t *ps) {
    const IMAGE_NT_HEADERS32 *nt = (const IMAGE_NT_HEADERS32 *)(ps + ((const IMAGE_DOS_HEADER *)ps)->e_lfanew);
    uint8_t *check = ps + LIMIT_CHECK;
    DWORD old;
    if (nt->FileHeader.TimeDateStamp != PS_TIME_STAMP || nt->OptionalHeader.SizeOfImage != PS_IMAGE_SIZE ||
        memcmp(check, LIMIT_CHECK_CODE, sizeof LIMIT_CHECK_CODE) ||
        memcmp(check + JUMP_DISTANCE + 1 + TO_THE_END, END_CODE, sizeof END_CODE)) {
        log_line("1.0.0 off: this is not the version of Proper Shaders we know.");
        return 0;
    }
    if (!VirtualProtect(check + JUMP_DISTANCE, 1, PAGE_EXECUTE_READWRITE, &old)) {
        log_line("1.0.0 off: Windows did not allow the change.");
        return 0;
    }
    check[JUMP_DISTANCE] = TO_THE_END;
    VirtualProtect(check + JUMP_DISTANCE, 1, old, &old);
    FlushInstructionCache(GetCurrentProcess(), check, sizeof LIMIT_CHECK_CODE);
    log_line("1.0.0 on.");
    return 1;
}

/* ProperShaders.asi can load after us, so we look for it for up to a minute. */
static DWORD WINAPI wait_for_proper_shaders(LPVOID unused) {
    (void)unused;
    for (int i = 0; i < 600; i++) {
        HMODULE ps = GetModuleHandleA("ProperShaders.asi");
        if (ps) {
            install((uint8_t *)ps);
            return 0;
        }
        Sleep(100);
    }
    log_line("1.0.0 off: Proper Shaders is not loaded.");
    return 0;
}

BOOL WINAPI DllMain(HINSTANCE module, DWORD reason, LPVOID reserved) {
    (void)reserved;
    if (reason == DLL_PROCESS_ATTACH) {
        GetModuleFileNameA(module, g_log_path, sizeof g_log_path - 4);
        char *dot = strrchr(g_log_path, '.');
        strcpy(dot ? dot : g_log_path + strlen(g_log_path), ".log");
        HMODULE ps = GetModuleHandleA("ProperShaders.asi");
        if (ps) {
            install((uint8_t *)ps);
        } else {
            HANDLE thread = CreateThread(NULL, 0, wait_for_proper_shaders, NULL, 0, NULL);
            if (thread) CloseHandle(thread);
        }
    }
    return TRUE;
}
