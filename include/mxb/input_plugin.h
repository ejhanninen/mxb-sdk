/* Support for a real device MX Bikes does not know, such as a pedal box of your own: the game's own interface for input plugins.
 * This does not need the SDK. Build a DLL with these functions, name it something.dli and put it in MX Bikes\plugins.
 * The game loads it when it starts.
 *
 * Read from beta21g and from what its own xinput64.dli answers. */
#ifndef MX_INPUT_PLUGIN_H
#define MX_INPUT_PLUGIN_H
#include <stdint.h>

#ifdef __cplusplus
#define MX_INPUT_EXPORT extern "C" __declspec(dllexport)
extern "C" {
#else
#define MX_INPUT_EXPORT __declspec(dllexport)
#endif

#pragma pack(push, 1)
typedef struct MxInputInfo {
    char name[100];           /* what the player sees */
    char id[40];              /* the same for the same device every time: the player's bindings are kept under it */
    int32_t number;           /* the game passes it to GetControllerData and SetControllerRumble */
    int8_t axes;              /* at most 6 */
    int8_t pad;
    int16_t axis_range[6][3]; /* least, most, middle */
    int8_t sliders;           /* at most 6: from 0 to slider_range */
    int8_t pad2;
    int16_t slider_range[6];
    int8_t buttons, hats, dials; /* at most 32, 2, 8 */
    int8_t dial_range[8];
    int8_t pad3;
} MxInputInfo;
typedef struct MxInputData {
    int16_t axis[6];
    int16_t slider[6];
    int8_t button[32];        /* 1 held */
    uint16_t hat[2];          /* 0 in the middle, else degrees * 100 + 1: 1 up, 9001 right */
    int8_t dial[8];
} MxInputData;
#pragma pack(pop)
#ifdef __cplusplus
static_assert(sizeof(MxInputInfo) == 0xd0 && sizeof(MxInputData) == 0x44, "the game's own sizes");
#endif

__declspec(dllexport) int Version(void);                /* 4, or 3 without SetControllerRumble */
__declspec(dllexport) int Startup(void);                /* 0 when all is well, else the game drops the plugin */
__declspec(dllexport) void Shutdown(void);
__declspec(dllexport) void Update(void);                /* every frame. May be missing */
__declspec(dllexport) void Reset(void);                 /* may be missing */
__declspec(dllexport) int GetNumControllers(void);      /* asked every two seconds */
__declspec(dllexport) int GetControllerInfo(int index, MxInputInfo *info);
__declspec(dllexport) int GetControllerData(int number, MxInputData *data); /* every frame, also after the device was pulled out */
__declspec(dllexport) int SetControllerRumble(int number, float left, float right);

#ifdef __cplusplus
}
#endif
#endif
