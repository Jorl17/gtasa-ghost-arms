/* Runs the function of Proper Shaders that records a mesh, loaded from ProperShaders.asi, for characters with different
 * numbers of bones, before and after our change. Usage: test_ghost_arms.exe <ProperShaders.asi> */
#include "ghost_arms.c"
#include <stdio.h>

/* This program starts at 0x400000 like the game, and this space covers the addresses of the game after it. */
static uint8_t g_space[0x1000000];
static uint8_t g_record[0x1000];
static uint8_t *g_record_pointer = g_record;
static uint32_t g_camera[1], g_state[0x400];
static float g_bones[0xE0 * 4], g_matrix[16];

static LONG WINAPI crashed(EXCEPTION_POINTERS *e) {
    printf("crash at 0x%X\n", (unsigned)e->ContextRecord->Eip);
    fflush(stdout);
    ExitProcess(3);
}
static void *__stdcall find_record(void *a, void *b) { (void)a; (void)b; return &g_record_pointer; }

#define U32(at) (*(volatile uint32_t *)(uintptr_t)(at))
static void record(uint32_t frame, const float *bones, uint32_t registers) {
    uint32_t function = 0x100900B0, mesh = 0x1234, matrix = (uint32_t)(uintptr_t)g_matrix;
    U32(0x103D4E68) = U32(0x1040C314) = frame;
    __asm__ volatile("push 0\n push %[n]\n push %[b]\n call eax\n add esp, 12\n"
                     : "+a"(function), "+c"(mesh), "+d"(matrix)
                     : [n] "S"(registers), [b] "D"(bones)
                     : "memory", "cc", "xmm0", "xmm1", "xmm2", "xmm3");
}
static int check(const char *name, int bones, int want_recorded, int want_registers) {
    memset(g_record, 0, sizeof g_record);
    U32(g_record + 0xC) = 0xFFFFFFFF;
    int registers = bones ? (bones + 1) * 3 : 0, ok = 1;
    for (uint32_t frame = 5; frame < 8; frame++) {
        record(frame, bones ? g_bones : NULL, (uint32_t)(registers > 0xE0 ? 0xE0 : registers));
        int recorded = U32(g_record + 0xC) == frame, count = (int)U32(g_record + 0x94);
        ok &= recorded == want_recorded && (!recorded || count == want_registers);
        if (recorded && count) ok &= !memcmp(g_record + 0xA0, g_bones, (size_t)count * 16);
        if (frame == 7) printf("%s, %d bones: %s, %d registers: %s\n", name, bones, recorded ? "recorded" : "left out", count, ok ? "ok" : "WRONG");
    }
    return ok;
}

int main(int argc, char **argv) {
    if (argc != 2) return 2;
    SetUnhandledExceptionFilter(crashed);
    DWORD old;
    if ((uintptr_t)g_space > 0xC97B24 || (uintptr_t)g_space + sizeof g_space < 0xC97B28) return 2;
    uint8_t *ps = VirtualAlloc((void *)0x10000000, PS_IMAGE_SIZE, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE);
    FILE *f = fopen(argv[1], "rb");
    if (!ps || !f) return 2;
    fread(ps, 1, 0x1000, f);
    const IMAGE_NT_HEADERS32 *nt = (const IMAGE_NT_HEADERS32 *)(ps + ((const IMAGE_DOS_HEADER *)ps)->e_lfanew);
    const IMAGE_SECTION_HEADER *s = IMAGE_FIRST_SECTION(nt);
    for (int i = 0; i < nt->FileHeader.NumberOfSections; i++) {
        fseek(f, (long)s[i].PointerToRawData, SEEK_SET);
        fread(ps + s[i].VirtualAddress, 1, s[i].SizeOfRawData, f);
    }
    fclose(f);
    VirtualProtect(ps, PS_IMAGE_SIZE, PAGE_EXECUTE_READWRITE, &old);
    ps[0x90750] = 0xE9; /* the lookup of the record */
    *(int32_t *)(ps + 0x90751) = (int32_t)((uintptr_t)find_record - 0x10090755);
    ps[0x4161D8] = 1;
    g_camera[0] = 0x77;
    U32(0xC97B24) = (uint32_t)(uintptr_t)g_camera;
    U32(0x104291B4) = (uint32_t)(uintptr_t)g_state;
    U32((uint8_t *)g_state + 0x954) = 0x77;
    for (int i = 0; i < 0xE0 * 4; i++) g_bones[i] = (float)i;

    int ok = 1;
    ok &= check("before, pedestrian", 32, 1, 99);
    ok &= check("before, CJ in a cutscene", 61, 1, 0); /* the fault: recorded without bones */
    strcpy(g_log_path, "test_ghost_arms.log");
    ok &= install(ps);
    ok &= check("after, car or object", 0, 1, 0);
    ok &= check("after, pedestrian", 32, 1, 99);
    ok &= check("after, largest that fits", 36, 1, 111);
    ok &= check("after, smallest that does not fit", 37, 0, 0);
    ok &= check("after, officer in a cutscene", 40, 0, 0);
    ok &= check("after, CJ in a cutscene", 61, 0, 0);
    ok &= !install(ps); /* the code is already changed, so it is not the code we know */
    printf(ok ? "all ok\n" : "FAILED\n");
    return !ok;
}
