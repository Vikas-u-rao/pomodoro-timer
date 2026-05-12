// timer.h - Timer control functions
#ifndef TIMER_H
#define TIMER_H

#include "types.h"

// Start a new timer (focus, short break, or long break)
void start_timer(int task_id, TimerType type);

// Stop the timer completely and reset all timer state
void stop_timer(void);

// Pause the running timer (saves current time)
void pause_timer(void);

// Resume a paused timer (restores saved time)
void resume_timer(void);

// Update timer every frame - handles countdown and completion detection
void update_timer(void);

#endif // TIMER_H
