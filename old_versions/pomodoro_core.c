// Pomodoro Focus Timer - Core Logic
// Contains all business logic: timer management, task operations, file I/O

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "pomodoro.h"

// Global state definitions
Task tasks[MAX_TASKS];
int task_count = 0;
Settings settings = {1500, 300, 900, 4, 1};  // 25min, 5min, 15min, 4 sessions, auto-start on

int timer_running = 0, timer_paused = 0, current_task_id = -1, session_count_for_break = 0;
float timer_seconds_remaining = 0.0f, timer_paused_at = 0.0f;
TimerType current_timer_type = TIMER_FOCUS;

ScreenState current_screen = SCREEN_MAIN;
DialogState current_dialog = DIALOG_NONE;
int selected_task_index = -1, edit_task_index = -1, input_priority = 0, input_sessions = 1;
int settings_focus_min = 25, settings_short_min = 5, settings_long_min = 15, settings_sessions = 4;
bool dropdown_edit_mode_add = false, dropdown_edit_mode_edit = false, settings_auto_breaks = true;

char status_message[256] = "Ready to start a focus session.";
char dialog_message[256] = "", input_title[100] = "";

Sound notification_sound;
Font customFont;

// ============================================================================
// FILE I/O FUNCTIONS
// ============================================================================

void load_tasks(void) {
    FILE *file = fopen("tasks.dat", "rb");
    if (file) {
        fread(&task_count, sizeof(int), 1, file);
        fread(tasks, sizeof(Task), task_count, file);
        fclose(file);
    }
}

void save_tasks(void) {
    FILE *file = fopen("tasks.dat", "wb");
    if (file) {
        fwrite(&task_count, sizeof(int), 1, file);
        fwrite(tasks, sizeof(Task), task_count, file);
        fclose(file);
    }
}

void load_settings(void) {
    FILE *file = fopen("settings.dat", "rb");
    if (file) {
        fread(&settings, sizeof(Settings), 1, file);
        fclose(file);
    }
}

void save_settings(void) {
    FILE *file = fopen("settings.dat", "wb");
    if (file) {
        fwrite(&settings, sizeof(Settings), 1, file);
        fclose(file);
    }
}

void export_to_csv(void) {
    FILE *file = fopen("report.csv", "w");
    if (!file) return;
    
    fprintf(file, "ID,Title,Priority,Estimated Sessions,Completed Sessions,Status\n");
    const char* priorities[] = {"", "High", "Medium", "Low"};
    
    for (int i = 0; i < task_count; i++) {
        fprintf(file, "%d,\"%s\",%s,%d,%d,%s\n",
                tasks[i].id, tasks[i].title, priorities[tasks[i].priority],
                tasks[i].estimated_sessions, tasks[i].completed_sessions,
                tasks[i].is_completed ? "Completed" : "In Progress");
    }
    fclose(file);
}

// ============================================================================
// TASK MANAGEMENT FUNCTIONS
// ============================================================================

int find_task_by_id(int id) {
    for (int i = 0; i < task_count; i++)
        if (tasks[i].id == id) return i;
    return -1;
}

void sort_tasks_by_priority(void) {
    for (int i = 0; i < task_count - 1; i++) {
        for (int j = 0; j < task_count - i - 1; j++) {
            if (tasks[j].priority > tasks[j + 1].priority) {
                Task temp = tasks[j];
                tasks[j] = tasks[j + 1];
                tasks[j + 1] = temp;
            }
        }
    }
}

// ============================================================================
// TIMER FUNCTIONS
// ============================================================================

void start_timer(int task_id, TimerType type) {
    timer_running = 1;
    current_timer_type = type;
    current_task_id = task_id;
    
    // Set duration
    switch (type) {
        case TIMER_FOCUS: timer_seconds_remaining = (float)settings.focus_duration; break;
        case TIMER_SHORT_BREAK: timer_seconds_remaining = (float)settings.short_break_duration; break;
        case TIMER_LONG_BREAK: timer_seconds_remaining = (float)settings.long_break_duration; break;
    }
    
    // Update status message
    const char *names[] = {"Focus session", "Short break", "Long break"};
    if (type == TIMER_FOCUS && task_id >= 0) {
        int idx = find_task_by_id(task_id);
        if (idx >= 0)
            snprintf(status_message, sizeof(status_message), "%s started for: %s", 
                     names[type], tasks[idx].title);
    } else {
        snprintf(status_message, sizeof(status_message), "%s started!", names[type]);
    }
}

void stop_timer(void) {
    timer_running = timer_paused = 0;
    timer_seconds_remaining = timer_paused_at = 0.0f;
    snprintf(status_message, sizeof(status_message), "Timer stopped.");
}

void pause_timer(void) {
    if (timer_running && !timer_paused) {
        timer_paused = 1;
        timer_paused_at = timer_seconds_remaining;
        snprintf(status_message, sizeof(status_message), "Timer PAUSED. Click 'Resume Timer' to continue.");
    }
}

void resume_timer(void) {
    if (timer_paused) {
        timer_paused = 0;
        timer_seconds_remaining = timer_paused_at;
        snprintf(status_message, sizeof(status_message), "Timer resumed!");
    }
}

void update_timer(void) {
    if (!timer_running || timer_paused) return;
    
    timer_seconds_remaining -= GetFrameTime();
    
    if (timer_seconds_remaining <= 0.0f) {
        timer_running = 0;
        timer_seconds_remaining = 0.0f;
        PlaySound(notification_sound);
        
        if (current_timer_type == TIMER_FOCUS) {
            // Increment completed sessions
            for (int i = 0; i < task_count; i++) {
                if (tasks[i].id == current_task_id) {
                    tasks[i].completed_sessions++;
                    save_tasks();
                    break;
                }
            }
            
            // Determine break type
            session_count_for_break++;
            bool is_long_break = session_count_for_break >= settings.sessions_until_long_break;
            
            if (is_long_break) {
                snprintf(status_message, sizeof(status_message), "Focus completed! Time for a long break.");
                snprintf(dialog_message, sizeof(dialog_message), 
                         "Focus session complete!\n\nGreat job! Time for a 15-minute long break.");
                session_count_for_break = 0;
                if (settings.auto_start_breaks) start_timer(-1, TIMER_LONG_BREAK);
            } else {
                snprintf(status_message, sizeof(status_message), "Focus completed! Time for a short break.");
                snprintf(dialog_message, sizeof(dialog_message), 
                         "Focus session complete!\n\nWell done! Time for a 5-minute short break.");
                if (settings.auto_start_breaks) start_timer(-1, TIMER_SHORT_BREAK);
            }
            current_dialog = DIALOG_FOCUS_COMPLETE;
        } else {
            // Break completed
            const char *type = (current_timer_type == TIMER_SHORT_BREAK) ? "Short break" : "Long break";
            snprintf(status_message, sizeof(status_message), "%s completed! Ready to focus again.", type);
            snprintf(dialog_message, sizeof(dialog_message), "Break complete!\n\n%s is over. Ready to focus again?", type);
            current_dialog = DIALOG_BREAK_COMPLETE;
        }
    }
}
