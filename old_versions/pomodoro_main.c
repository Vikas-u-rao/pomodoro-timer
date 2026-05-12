// Pomodoro Focus Timer - Main & UI
// Contains UI rendering functions and main entry point

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "raylib.h"

#define RAYGUI_IMPLEMENTATION
#include "raygui.h"

#include "pomodoro.h"

// ============================================================================
// UI HELPER FUNCTIONS
// ============================================================================

void draw_label(const char* text, float x, float y, float size) {
    DrawTextEx(customFont, text, (Vector2){x, y}, size, 0.8f, BLACK);
}

void draw_dialog(void) {
    if (current_dialog == DIALOG_NONE) return;
    
    // Semi-transparent overlay
    DrawRectangle(0, 0, WINDOW_WIDTH, WINDOW_HEIGHT, (Color){0, 0, 0, 150});
    
    // Dialog box
    Rectangle box = {200, 200, 600, 300};
    DrawRectangle(box.x, box.y, box.width, box.height, WHITE);
    DrawRectangleLines(box.x, box.y, box.width, box.height, DARKBLUE);
    
    // Title
    const char* title = (current_dialog == DIALOG_FOCUS_COMPLETE) ? "🎉 Session Complete!" : "✅ Break Complete!";
    Color color = (current_dialog == DIALOG_FOCUS_COMPLETE) ? (Color){34, 139, 34, 255} : (Color){70, 130, 180, 255};
    Vector2 title_size = MeasureTextEx(customFont, title, 36, 1.2f);
    DrawTextEx(customFont, title, (Vector2){box.x + (box.width - title_size.x) / 2, box.y + 30}, 36, 1.2f, color);
    
    // Message (multi-line)
    char line1[128], line2[128];
    sscanf(dialog_message, "%[^\n]\n\n%[^\n]", line1, line2);
    
    Vector2 msg1_size = MeasureTextEx(customFont, line1, 22, 0.9f);
    DrawTextEx(customFont, line1, (Vector2){box.x + (box.width - msg1_size.x) / 2, box.y + 110}, 22, 0.9f, DARKGRAY);
    
    Vector2 msg2_size = MeasureTextEx(customFont, line2, 22, 0.9f);
    DrawTextEx(customFont, line2, (Vector2){box.x + (box.width - msg2_size.x) / 2, box.y + 150}, 22, 0.9f, DARKGRAY);
    
    // OK button
    Rectangle btn = {box.x + (box.width - 150) / 2, box.y + 220, 150, 50};
    if (GuiButton(btn, "OK") || IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_ENTER))
        current_dialog = DIALOG_NONE;
}

// ============================================================================
// UI SCREENS
// ============================================================================

void draw_main_screen(void) {
    // Title
    DrawTextEx(customFont, "Pomodoro Focus Timer", (Vector2){30, 15}, 42, 1.5f, DARKBLUE);
    
    // Timer display (MM:SS)
    int min = (int)timer_seconds_remaining / 60, sec = (int)timer_seconds_remaining % 60;
    char timer_text[32];
    snprintf(timer_text, sizeof(timer_text), "%02d:%02d", min, sec);
    
    DrawRectangle(30, 70, 940, 130, (Color){240, 240, 240, 100});
    DrawRectangleLines(30, 70, 940, 130, timer_running ? RED : GRAY);
    Vector2 size = MeasureTextEx(customFont, timer_text, 90, 3);
    DrawTextEx(customFont, timer_text, (Vector2){WINDOW_WIDTH / 2 - size.x / 2, 95}, 90, 3, timer_running ? RED : DARKGRAY);
    
    // Progress bar
    float progress = 0.0f;
    if (timer_running) {
        int durations[] = {settings.focus_duration, settings.short_break_duration, settings.long_break_duration};
        progress = 1.0f - (timer_seconds_remaining / durations[current_timer_type]);
    }
    
    DrawRectangle(40, 175, 920, 15, (Color){200, 200, 200, 80});
    DrawRectangle(40, 175, 920 * progress, 15, timer_running ? (Color){255, 100, 100, 200} : (Color){100, 149, 237, 150});
    DrawRectangleLines(40, 175, 920, 15, GRAY);
    
    // Status message
    DrawTextEx(customFont, status_message, (Vector2){40, 205}, 20, 0.8f, DARKGREEN);
    
    // Control buttons - Row 1
    Rectangle btn = {30, 240, 180, 50};
    if (GuiButton(btn, "Start Session") && selected_task_index >= 0 && !timer_running)
        start_timer(tasks[selected_task_index].id, TIMER_FOCUS);
    
    btn.x += 190;
    if (GuiButton(btn, timer_paused ? "Resume Timer" : "Stop/Pause")) {
        if (timer_paused) resume_timer();
        else if (timer_running) pause_timer();
    }
    
    btn.x += 190;
    if (GuiButton(btn, "Add Task")) {
        current_screen = SCREEN_ADD_TASK;
        memset(input_title, 0, sizeof(input_title));
        input_priority = input_sessions = 0;
        input_sessions = 1;
        dropdown_edit_mode_add = false;
    }
    
    btn.x += 190;
    if (GuiButton(btn, "Edit Task") && selected_task_index >= 0) {
        current_screen = SCREEN_EDIT_TASK;
        edit_task_index = selected_task_index;
        strncpy(input_title, tasks[selected_task_index].title, sizeof(input_title) - 1);
        input_priority = tasks[selected_task_index].priority - 1;
        input_sessions = tasks[selected_task_index].estimated_sessions;
        dropdown_edit_mode_edit = false;
    }
    
    btn.x += 190;
    if (GuiButton(btn, "Settings")) {
        current_screen = SCREEN_SETTINGS;
        settings_focus_min = settings.focus_duration / 60;
        settings_short_min = settings.short_break_duration / 60;
        settings_long_min = settings.long_break_duration / 60;
        settings_sessions = settings.sessions_until_long_break;
        settings_auto_breaks = settings.auto_start_breaks;
    }
    
    // Control buttons - Row 2
    btn = (Rectangle){30, 300, 180, 50};
    if (GuiButton(btn, "Delete Task") && selected_task_index >= 0) {
        for (int i = selected_task_index; i < task_count - 1; i++)
            tasks[i] = tasks[i + 1];
        task_count--;
        selected_task_index = -1;
        save_tasks();
        snprintf(status_message, sizeof(status_message), "Task deleted.");
    }
    
    btn.x += 190;
    if (GuiButton(btn, "Mark Complete") && selected_task_index >= 0) {
        tasks[selected_task_index].is_completed = 1;
        save_tasks();
        snprintf(status_message, sizeof(status_message), "Task marked as complete!");
    }
    
    btn.x += 190;
    if (GuiButton(btn, "Export CSV")) {
        export_to_csv();
        snprintf(status_message, sizeof(status_message), "Tasks exported to report.csv");
    }
    
    // Task list header
    DrawTextEx(customFont, "Active Tasks", (Vector2){30, 365}, 28, 1.2f, DARKBLUE);
    DrawTextEx(customFont, "Priority determines task order: High > Medium > Low", (Vector2){280, 371}, 14, 0.6f, DARKGRAY);
    DrawTextEx(customFont, "Priority | Title | Sessions", (Vector2){40, 400}, 18, 0.8f, DARKGRAY);
    DrawLine(30, 425, 970, 425, GRAY);
    
    // Active tasks list
    int y = 435, shown = 0;
    const char* priorities[] = {"", "High", "Medium", "Low"};
    
    for (int i = 0; i < task_count && shown < 5; i++) {
        if (tasks[i].is_completed) continue;  // Skip completed
        
        if (i == selected_task_index)
            DrawRectangle(30, y - 2, 940, 35, SKYBLUE);
        
        Rectangle rect = {30, y - 2, 940, 35};
        if (CheckCollisionPointRec(GetMousePosition(), rect) && IsMouseButtonPressed(MOUSE_LEFT_BUTTON))
            selected_task_index = i;
        
        char line[256];
        snprintf(line, sizeof(line), "%s | %s | %d/%d", priorities[tasks[i].priority],
                 tasks[i].title, tasks[i].completed_sessions, tasks[i].estimated_sessions);
        DrawTextEx(customFont, line, (Vector2){40, y}, 18, 0.8f, BLACK);
        
        y += 37;
        shown++;
    }
    
    // Completed tasks section
    DrawLine(30, y + 10, 970, y + 10, GRAY);
    DrawTextEx(customFont, "Completed Tasks", (Vector2){30, y + 20}, 24, 1.0f, DARKGREEN);
    y += 60;
    
    for (int i = 0, shown = 0; i < task_count && shown < 3; i++) {
        if (!tasks[i].is_completed) continue;  // Only show completed
        
        char line[256];
        snprintf(line, sizeof(line), "%s | %s | %d/%d [DONE]", priorities[tasks[i].priority],
                 tasks[i].title, tasks[i].completed_sessions, tasks[i].estimated_sessions);
        DrawTextEx(customFont, line, (Vector2){40, y}, 16, 0.7f, DARKGRAY);
        Vector2 text_size = MeasureTextEx(customFont, line, 16, 0.7f);
        DrawLine(40, y + 8, 40 + text_size.x, y + 8, GRAY);  // Strikethrough
        
        y += 30;
        shown++;
    }
    
    // Instructions
    DrawTextEx(customFont, "Click on a task to select it, then click 'Start Session' to begin timer.", 
               (Vector2){30, 715}, 16, 0.8f, DARKGRAY);
    
    draw_dialog();  // Draw completion dialog if active
}

void draw_add_task_screen(void) {
    DrawTextEx(customFont, "Add New Task", (Vector2){30, 20}, 42, 1.5f, DARKBLUE);
    
    // Title input
    draw_label("Task Title:", 60, 100, 24);
    GuiTextBox((Rectangle){60, 140, 700, 50}, input_title, 99, true);
    
    // Priority dropdown
    draw_label("Priority:", 60, 220, 24);
    if (GuiDropdownBox((Rectangle){60, 260, 250, 50}, "High;Medium;Low", &input_priority, dropdown_edit_mode_add))
        dropdown_edit_mode_add = !dropdown_edit_mode_add;
    
    // Sessions spinner
    draw_label("Estimated Sessions:", 60, 340, 24);
    GuiSpinner((Rectangle){60, 380, 250, 50}, NULL, &input_sessions, 1, 99, false);
    
    // Buttons
    if (GuiButton((Rectangle){60, 480, 180, 50}, "Cancel")) {
        current_screen = SCREEN_MAIN;
        dropdown_edit_mode_add = false;
    }
    
    if (GuiButton((Rectangle){260, 480, 180, 50}, "Add Task") && strlen(input_title) > 0 && task_count < MAX_TASKS) {
        Task new_task = {
            .id = (task_count == 0) ? 1 : tasks[task_count - 1].id + 1,
            .priority = input_priority + 1,
            .estimated_sessions = input_sessions,
            .completed_sessions = 0,
            .is_completed = 0
        };
        strncpy(new_task.title, input_title, sizeof(new_task.title) - 1);
        
        tasks[task_count++] = new_task;
        sort_tasks_by_priority();
        save_tasks();
        
        current_screen = SCREEN_MAIN;
        dropdown_edit_mode_add = false;
        snprintf(status_message, sizeof(status_message), "Task added successfully!");
    }
}

void draw_edit_task_screen(void) {
    DrawTextEx(customFont, "Edit Task", (Vector2){30, 20}, 42, 1.5f, DARKBLUE);
    
    if (edit_task_index < 0 || edit_task_index >= task_count) {
        current_screen = SCREEN_MAIN;
        return;
    }
    
    // Title input
    draw_label("Task Title:", 60, 100, 24);
    GuiTextBox((Rectangle){60, 140, 700, 50}, input_title, 99, true);
    
    // Priority dropdown
    draw_label("Priority:", 60, 220, 24);
    if (GuiDropdownBox((Rectangle){60, 260, 250, 50}, "High;Medium;Low", &input_priority, dropdown_edit_mode_edit))
        dropdown_edit_mode_edit = !dropdown_edit_mode_edit;
    
    // Sessions spinner
    draw_label("Estimated Sessions:", 60, 340, 24);
    GuiSpinner((Rectangle){60, 380, 250, 50}, NULL, &input_sessions, 1, 99, false);
    
    // Buttons
    if (GuiButton((Rectangle){60, 480, 180, 50}, "Cancel")) {
        current_screen = SCREEN_MAIN;
        edit_task_index = -1;
        dropdown_edit_mode_edit = false;
    }
    
    if (GuiButton((Rectangle){260, 480, 180, 50}, "Save Changes") && strlen(input_title) > 0) {
        strncpy(tasks[edit_task_index].title, input_title, sizeof(tasks[edit_task_index].title) - 1);
        tasks[edit_task_index].priority = input_priority + 1;
        tasks[edit_task_index].estimated_sessions = input_sessions;
        
        sort_tasks_by_priority();
        save_tasks();
        current_screen = SCREEN_MAIN;
        edit_task_index = -1;
        dropdown_edit_mode_edit = false;
        snprintf(status_message, sizeof(status_message), "Task updated successfully!");
    }
}

void draw_settings_screen(void) {
    DrawTextEx(customFont, "Settings", (Vector2){30, 20}, 42, 1.5f, DARKBLUE);
    
    // Duration settings
    draw_label("Focus Duration (minutes):", 60, 100, 24);
    GuiSpinner((Rectangle){60, 140, 250, 50}, NULL, &settings_focus_min, 1, 240, false);
    
    draw_label("Short Break Duration (minutes):", 60, 210, 24);
    GuiSpinner((Rectangle){60, 250, 250, 50}, NULL, &settings_short_min, 1, 240, false);
    
    draw_label("Long Break Duration (minutes):", 60, 320, 24);
    GuiSpinner((Rectangle){60, 360, 250, 50}, NULL, &settings_long_min, 1, 240, false);
    
    draw_label("Sessions Until Long Break:", 60, 430, 24);
    GuiSpinner((Rectangle){60, 470, 250, 50}, NULL, &settings_sessions, 2, 10, false);
    
    // Auto-start checkbox
    draw_label("Auto-start Breaks:", 60, 540, 24);
    GuiCheckBox((Rectangle){60, 580, 25, 25}, NULL, &settings_auto_breaks);
    
    // Buttons
    if (GuiButton((Rectangle){60, 640, 180, 50}, "Cancel"))
        current_screen = SCREEN_MAIN;
    
    if (GuiButton((Rectangle){260, 640, 180, 50}, "Save Settings")) {
        settings.focus_duration = settings_focus_min * 60;
        settings.short_break_duration = settings_short_min * 60;
        settings.long_break_duration = settings_long_min * 60;
        settings.sessions_until_long_break = settings_sessions;
        settings.auto_start_breaks = settings_auto_breaks;
        save_settings();
        current_screen = SCREEN_MAIN;
        snprintf(status_message, sizeof(status_message), "Settings saved successfully!");
    }
}

// ============================================================================
// MAIN ENTRY POINT
// ============================================================================

int main(void) {
    // Initialize window
    InitWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "Pomodoro Focus Timer");
    SetTargetFPS(60);
    InitAudioDevice();
    
    // Generate notification sound (800Hz beep, 0.2 seconds)
    Wave wave = {.frameCount = 8820, .sampleRate = 44100, .sampleSize = 16, .channels = 1};
    short *data = (short *)malloc(wave.frameCount * sizeof(short));
    for (unsigned int i = 0; i < wave.frameCount; i++)
        data[i] = (short)(32000.0f * sinf(2.0f * PI * 800.0f * i / 44100.0f));
    wave.data = data;
    notification_sound = LoadSoundFromWave(wave);
    UnloadWave(wave);
    
    // Load window icon
    Image icon = LoadImage("icon.png");
    if (icon.data) {
        SetWindowIcon(icon);
        UnloadImage(icon);
    }
    
    // Load custom font
    customFont = LoadFontEx("C:/Windows/Fonts/segoeui.ttf", 48, 0, 0);
    SetTextureFilter(customFont.texture, TEXTURE_FILTER_BILINEAR);
    
    // Load data from files
    load_tasks();
    load_settings();
    sort_tasks_by_priority();
    
    // Set GUI style
    GuiSetStyle(DEFAULT, TEXT_SIZE, 22);
    GuiSetFont(customFont);
    
    // Main game loop
    while (!WindowShouldClose()) {
        // Update timer
        if (timer_running) update_timer();
        
        // Render
        BeginDrawing();
        ClearBackground(RAYWHITE);
        
        switch (current_screen) {
            case SCREEN_MAIN: draw_main_screen(); break;
            case SCREEN_ADD_TASK: draw_add_task_screen(); break;
            case SCREEN_EDIT_TASK: draw_edit_task_screen(); break;
            case SCREEN_SETTINGS: draw_settings_screen(); break;
        }
        
        EndDrawing();
    }
    
    // Cleanup
    UnloadSound(notification_sound);
    CloseAudioDevice();
    UnloadFont(customFont);
    CloseWindow();
    
    return 0;
}
