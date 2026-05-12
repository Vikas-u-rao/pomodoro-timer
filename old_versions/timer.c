// timer.c - Timer control implementation
#include "timer.h"
#include "task.h"
#include "fileio.h"
#include <stdio.h>
#include <string.h>

// Start a new timer (focus, short break, or long break)
void start_timer(int task_id, TimerType type) {
    timer_running = 1;
    current_timer_type = type;
    current_task_id = task_id;
    
    // Set timer duration based on type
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

// Stop the timer completely and reset all timer state
void stop_timer(void) {
    timer_running = timer_paused = 0;
    timer_seconds_remaining = timer_paused_at = 0.0f;
    snprintf(status_message, sizeof(status_message), "Timer stopped.");
}

// Pause the running timer (saves current time)
void pause_timer(void) {
    if (timer_running && !timer_paused) {
        timer_paused = 1;
        timer_paused_at = timer_seconds_remaining;  // Save time when paused
        snprintf(status_message, sizeof(status_message), "Timer PAUSED. Click 'Resume Timer' to continue.");
    }
}

// Resume a paused timer (restores saved time)
void resume_timer(void) {
    if (timer_paused) {
        timer_paused = 0;
        timer_seconds_remaining = timer_paused_at;  // Restore saved time
        snprintf(status_message, sizeof(status_message), "Timer resumed!");
    }
}

// Update timer every frame - called 60 times per second
// Handles countdown, completion detection, and triggers notifications
void update_timer(void) {
    if (!timer_running || timer_paused) return;  // Don't update if stopped or paused
    
    timer_seconds_remaining -= GetFrameTime();  // Decrease time by frame duration
    
    // Timer has completed
    if (timer_seconds_remaining <= 0.0f) {
        timer_running = 0;
        timer_seconds_remaining = 0.0f;
        PlaySound(notification_sound);  // Play notification beep
        
        if (current_timer_type == TIMER_FOCUS) {
            // Focus session completed - increment the task's completed sessions
            for (int i = 0; i < task_count; i++) {
                if (tasks[i].id == current_task_id) {
                    tasks[i].completed_sessions++;
                    save_tasks();  // Save progress immediately
                    break;
                }
            }
            
            // Determine if it's time for a long break (after X focus sessions)
            session_count_for_break++;
            bool is_long_break = session_count_for_break >= settings.sessions_until_long_break;
            
            if (is_long_break) {
                snprintf(status_message, sizeof(status_message), "Focus completed! Time for a long break.");
                snprintf(dialog_message, sizeof(dialog_message), 
                         "Focus session complete!\n\nGreat job! Time for a 15-minute long break.");
                session_count_for_break = 0;  // Reset counter
                if (settings.auto_start_breaks) start_timer(-1, TIMER_LONG_BREAK);
            } else {
                snprintf(status_message, sizeof(status_message), "Focus completed! Time for a short break.");
                snprintf(dialog_message, sizeof(dialog_message), 
                         "Focus session complete!\n\nWell done! Time for a 5-minute short break.");
                if (settings.auto_start_breaks) start_timer(-1, TIMER_SHORT_BREAK);
            }
            current_dialog = DIALOG_FOCUS_COMPLETE;  // Show completion dialog
        } else {
            // Break completed
            const char *type = (current_timer_type == TIMER_SHORT_BREAK) ? "Short break" : "Long break";
            snprintf(status_message, sizeof(status_message), "%s completed! Ready to focus again.", type);
            snprintf(dialog_message, sizeof(dialog_message), "Break complete!\n\n%s is over. Ready to focus again?", type);
            current_dialog = DIALOG_BREAK_COMPLETE;  // Show completion dialog
        }
    }
}
