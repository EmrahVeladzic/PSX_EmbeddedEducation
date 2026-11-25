#ifndef REGION_H
#define REGION_H

#define REGION_PAL  true
#define REGION_NTSC false

#ifndef REGION
#define REGION REGION_PAL
#endif

#ifndef IS_INTERLACED
#define IS_INTERLACED true
#endif

#define SCREEN_H_MODE       GPU_H320
#define SCREEN_W            320
#define DISPLAY_START_X     608

#define F_BUFF_X0 0
#define F_BUFF_X1 0
#define F_BUFF_Y0 0

#if REGION == REGION_PAL
#define REGION_VIDEO_MODE   GPU_PAL
#define TARGET_FPS          50
#define FIELD_LINES         256
#define DISPLAY_CENTER_Y    0xA3
#else
#define REGION_VIDEO_MODE   GPU_NTSC
#define TARGET_FPS          60
#define FIELD_LINES         240
#define DISPLAY_CENTER_Y    0x88
#endif

#if IS_INTERLACED
#define SCREEN_V_MODE       (GPU_V480 | GPU_INTERLACE)
#define SCREEN_H            (FIELD_LINES * 2)
#define SCREEN_H_DIVISOR    4
#define F_BUFF_Y1           0
#else
#define SCREEN_V_MODE       (GPU_V240)
#define SCREEN_H            (FIELD_LINES)
#define SCREEN_H_DIVISOR    2
#define F_BUFF_Y1           256
#endif

#endif