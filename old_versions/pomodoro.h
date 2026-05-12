// Pomodoro Focus Timer - Header File
// Contains all data structures, constants, and function declarations

#ifndef POMODORO_H
#define POMODORO_H

#include "raylib.h"

// Constants
#define MAX_TASKS 100
#define WINDOW_WIDTH 1000
#define WINDOW_HEIGHT 750

// Enumerations
typedef enum { TIMER_FOCUS, TIMER_SHORT_BREAK, TIMER_LONG_BREAK } TimerType;
typedef enum { SCREEN_MAIN, SCREEN_ADD_TASK, SCREEN_EDIT_TASK, SCREEN_SETTINGS } ScreenState;
typedef enum { DIALOG_NONE, DIALOG_FOCUS_COMPLETE, DIALOG_BREAK_COMPLETE } DialogState;

// Structures
typedef struct {
    int focus_duration, short_break_duration, long_break_duration;
    int sessions_until_long_break, auto_start_breaks;
} Settings;

typedef struct {
    int id, priority, estimated_sessions, completed_sessions, is_completed;
    char title[100];
} Task;

// Global state (extern - defined in pomodoro_core.c)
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
extern char status_message[256], dialog_message[256], input_title[100];
extern Sound notification_sound;
extern Font customFont;

// Function declarations - Core Logic (pomodoro_core.c)
void load_tasks(void);
void save_tasks(void);
void load_settings(void);
void save_settings(void);
void export_to_csv(void);
void sort_tasks_by_priority(void);
int find_task_by_id(int id);
void start_timer(int task_id, TimerType type);
void stop_timer(void);
void pause_timer(void);
void resume_timer(void);
void update_timer(void);

// Function declarations - UI (pomodoro_main.c)
void draw_main_screen(void);
void draw_add_task_screen(void);
void draw_edit_task_screen(void);
void draw_settings_screen(void);
void draw_dialog(void);
void draw_label(const char* text, float x, float y, float size);

#endif // POMODORO_H
