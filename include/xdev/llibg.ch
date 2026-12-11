/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev Runtime
 * File......: llibg.ch
 *
 */

#ifndef LLIBG_CH
#define LLIBG_CH

#define LLM_COOR_TEXT           0
#define LLM_COOR_GRAPH          1

#define LLM_BUTTON_UP           0
#define LLM_BUTTON_DOWN         1

#define LLM_CURSOR_ARROW       -1
#define LLM_CURSOR_SIZE_NS     -2
#define LLM_CURSOR_SIZE_WE     -3
#define LLM_CURSOR_SIZE_NW_SE  -4
#define LLM_CURSOR_SIZE_NE_SW  -5
#define LLM_CURSOR_HAND        -6
#define LLM_CURSOR_FINGER      -7
#define LLM_CURSOR_CROSS       -8
#define LLM_CURSOR_WAIT        -9

#define LLM_STATE_X             1
#define LLM_STATE_Y             2
#define LLM_STATE_ROW           3
#define LLM_STATE_COL           4
#define LLM_STATE_LEFT          5
#define LLM_STATE_RIGHT         6
#define LLM_STATE_VISIBLE       7
#define LLM_STATE_DRIVER        8
#define LLM_STATE_SHAPE         9
#define LLM_STATE_CLICKS_LEFT  10
#define LLM_STATE_CLICKS_RIGHT 11  /* the presses of the right button since the last MState() */
#define LLM_STATE_LEN          11

#define LLM_CLIP_X1             1  /* the region in pixels */
#define LLM_CLIP_Y1             2
#define LLM_CLIP_X2             3
#define LLM_CLIP_Y2             4
#define LLM_CLIP_TOP            5  /* the region in rows and columns */
#define LLM_CLIP_LEFT           6
#define LLM_CLIP_BOTTOM         7
#define LLM_CLIP_RIGHT          8
#define LLM_CLIP_COOR_TYPE      9  /* LLM_COOR_TEXT or LLM_COOR_GRAPH: how MSetClip() was given it */
#define LLM_CLIP_LEN            9

#endif /* LLIBG_CH */
