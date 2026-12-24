/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev TUI
 * File......: internal.ch
 *
 */

#ifndef INTERNAL_CH
#define INTERNAL_CH

/* The inside of xDev TUI, not part of its API */

/* What a control did with a key, __Control:OnKey() */
#define KEY_IGNORED   0   /* the key is not for the control: the window goes on with it */
#define KEY_HANDLED   1   /* the control used the key */
#define KEY_NEXT      2   /* the focus goes to the next control */
#define KEY_PREV      3   /* the focus goes to the previous control */

/* A line of the screen, __Memo:lines */
#define LINE_PARAGRAPH  1   /* the position of its paragraph */
#define LINE_START      2   /* its first character in the paragraph */
#define LINE_LENGTH     3   /* the number of its characters */

/* An item of a menu, __Menu:items; a line between the items has no label */
#define ITEM_LABEL    1
#define ITEM_KEY      2
#define ITEM_ACTION   3
#define ITEM_WHEN     4

/* What the close button of the window of the system does, GtSetCloseMode() */
#define CLOSE_KEY     1   /* it gives K_CLOSE */

/* The desktop left around the App when it stops taking the whole screen */
#define DESKTOP_ROWS  2
#define DESKTOP_COLS  4

#endif /* INTERNAL_CH */
