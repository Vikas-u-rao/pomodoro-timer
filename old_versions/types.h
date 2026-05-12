// types.h - Common types, constants, and global state declarations
#ifndef TYPES_H
#define TYPES_H

#include "raylib.h"
#include <stdbool.h>

// Application constants
#define MAX_TASKS 100
#define WINDOW_WIDTH 1000
#define WINDOW_HEIGHT 750

// Timer types for tracking different session types
typedef enum {
    TIMER_FOCUS,
    TIMER_SHORT_BREAK,
    TIMER_LONG_BREAK
} TimerType;

// Screen states for navigation between different UI views
typedef enum {
    SCREEN_MAIN,
    SCREEN_ADD_TASK,
    SCREEN_EDIT_TASK,
    SCREEN_SETTINGS
} ScreenState;

// Dialog states for showing completion notifications
typedef enum {
    DIALOG_NONE,
    DIALOG_FOCUS_COMPLETE,
    DIALOG_BREAK_COMPLETE
} DialogState;

// Settings structure - stores user preferences (all durations in seconds)
typedef struct {
    int focus_duration;
    int short_break_duration;
    int long_break_duration;
    int sessions_until_long_break;
    int auto_start_breaks;
} Settings;

// Task structure - represents a single task with tracking info
typedef struct {
    int id;
    int priority;           // 1=High, 2=Medium, 3=Low
    int estimated_sessions;
    int completed_sessions;
    int is_completed;
    char title[100];
} Task;

// Global state - External declarations (defined in main.c)
extern Task tasks[MAX_TASKS];
extern int task_count;
extern Settings settings;

extern int timer_running, timer_paused, current_task_id, session_count_for_break;
extern float timer_seconds_remaining, timer_paused_at;
extern TimerType current_timer_type;

extern ScreenState current_screen;
extern DialogState current_dialog;
extern int selected_task_index, edit_task_index, input_priority, input_sessions;
extern int settings_focus_min, settings_short_min, settings_long_min, settings_sessions;
extern bool dropdown_edit_mode_add, dropdown_edit_mode_edit, settings_auto_breaks;

extern char status_message[256];
extern char dialog_message[256];
extern char input_title[100];

extern Sound notification_sound;
extern Font customFont;

#endif // TYPES_H
