// Pomodoro Focus Timer with Integrated Task Manager - Raylib Edition

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <math.h>
#include "raylib.h"

#define RAYGUI_IMPLEMENTATION
#include "raygui.h"

// Constants
#define MAX_TASKS 100
#define DATA_FILE "tasks.dat"
#define REPORT_FILE "report.csv"
#define SETTINGS_FILE "settings.dat"

#define WINDOW_WIDTH 1000
#define WINDOW_HEIGHT 750

// Timer types
typedef enum {
    TIMER_FOCUS,
    TIMER_SHORT_BREAK,
    TIMER_LONG_BREAK
} TimerType;

// UI States
typedef enum {
    SCREEN_MAIN,
    SCREEN_ADD_TASK,
    SCREEN_EDIT_TASK,
    SCREEN_SETTINGS
} ScreenState;

// Dialog states
typedef enum {
    DIALOG_NONE,
    DIALOG_FOCUS_COMPLETE,
    DIALOG_BREAK_COMPLETE
} DialogState;

// Settings structure
typedef struct {
    int focus_duration;       // in seconds (default 1500 = 25 min)
    int short_break_duration; // in seconds (default 300 = 5 min)
    int long_break_duration;  // in seconds (default 900 = 15 min)
    int sessions_until_long_break; // default 4
    int auto_start_breaks;    // 0 or 1
} Settings;

// Task structure
typedef struct {
    int id;
    char title[100];
    int priority;           // 1=High, 2=Medium, 3=Low
    int estimated_sessions;
    int completed_sessions;
    int is_completed;
} Task;

// Global variables
Task tasks[MAX_TASKS];
int task_count = 0;
Settings settings = {1500, 300, 900, 4, 1}; // defaults

// Timer state
int timer_running = 0;
int timer_paused = 0;
float timer_seconds_remaining = 0.0f;
float timer_paused_at = 0.0f;
int current_task_id = -1;
int session_count_for_break = 0;
TimerType current_timer_type = TIMER_FOCUS;

// UI state
ScreenState current_screen = SCREEN_MAIN;
int selected_task_index = -1;
int scroll_index = 0;
char status_message[256] = "Ready to start a focus session.";

// Dialog state
DialogState current_dialog = DIALOG_NONE;
char dialog_message[256] = "";

// Notification sound
Sound notification_sound;

// Font
Font customFont;
int fontSize = 24;

// Input buffers for dialogs
char input_title[100] = "";
int input_priority = 0;
int input_sessions = 1;
int edit_task_index = -1;
bool dropdown_edit_mode_add = false;
bool dropdown_edit_mode_edit = false;

// Settings input
int settings_focus_min = 25;
int settings_short_min = 5;
int settings_long_min = 15;
int settings_sessions = 4;
bool settings_auto_breaks = true;

// Function prototypes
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
void start_break_timer(TimerType break_type);

void draw_main_screen(void);
void draw_add_task_screen(void);
void draw_edit_task_screen(void);
void draw_settings_screen(void);

// Helper functions
void draw_label(const char* text, float x, float y, float size) {
    DrawTextEx(customFont, text, (Vector2){x, y}, size, 0.8f, BLACK);
}

void draw_setting_spinner(const char* label, int* value, int min, int max, float y) {
    draw_label(label, 60, y, 26);
    GuiSpinner((Rectangle){60, y + 40, 250, 50}, NULL, value, min, max, false);
}

bool draw_cancel_submit_buttons(const char* submitText, float y) {
    Rectangle btnCancel = {60, y, 180, 50};
    Rectangle btnSubmit = {260, y, 180, 50};
    
    if (GuiButton(btnCancel, "Cancel")) return false;  // Cancel clicked
    if (GuiButton(btnSubmit, submitText)) return true;  // Submit clicked
    return false;  // No action
}

// ============================================================================
// MAIN FUNCTION

int main(void) {
    // Initialize window
    InitWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "Pomodoro Focus Timer");
    SetTargetFPS(60);
    
    // Initialize audio device
    InitAudioDevice();
    
    // Generate notification sound (simple beep)
    Wave wave = {0};
    wave.frameCount = 8820;  // 0.2 seconds at 44100 Hz
    wave.sampleRate = 44100;
    wave.sampleSize = 16;
    wave.channels = 1;
    
    short *data = (short *)malloc(wave.frameCount * sizeof(short));
    for (unsigned int i = 0; i < wave.frameCount; i++) {
        data[i] = (short)(32000.0f * sinf(2.0f * PI * 800.0f * i / 44100.0f));
    }
    wave.data = data;
    
    notification_sound = LoadSoundFromWave(wave);
    UnloadWave(wave);
    
    // Set window icon
    Image icon = LoadImage("icon.png");
    if (icon.data != NULL) {
        SetWindowIcon(icon);
        UnloadImage(icon);
    }
    
    // Load Segoe UI font (Windows)
    customFont = LoadFontEx("C:/Windows/Fonts/segoeui.ttf", 48, 0, 0);
    SetTextureFilter(customFont.texture, TEXTURE_FILTER_BILINEAR);
    
    // Load data
    load_tasks();
    load_settings();
    
    // Sort tasks by priority after loading
    sort_tasks_by_priority();
    
    // Set GuiStyle (larger text for better readability)
    GuiSetStyle(DEFAULT, TEXT_SIZE, 26);
    GuiSetFont(customFont);
    
    // Main application loop
    while (!WindowShouldClose()) {
        // Update
        if (timer_running) {
            update_timer();
        }
        
        // Draw
        BeginDrawing();
        ClearBackground(RAYWHITE);
        
        switch (current_screen) {
            case SCREEN_MAIN:
                draw_main_screen();
                break;
            case SCREEN_ADD_TASK:
                draw_add_task_screen();
                break;
            case SCREEN_EDIT_TASK:
                draw_edit_task_screen();
                break;
            case SCREEN_SETTINGS:
                draw_settings_screen();
                break;
        }
        
        EndDrawing();
    }
    
    // Program exit
    UnloadSound(notification_sound);
    CloseAudioDevice();
    UnloadFont(customFont);
    CloseWindow();
    
    return 0;
}

// ============================================================================
// TIMER FUNCTIONS

void start_timer(int task_id, TimerType type) {
    timer_running = 1;
    current_timer_type = type;
    current_task_id = task_id;
    
    // Set duration based on timer type
    switch (type) {
        case TIMER_FOCUS:
            timer_seconds_remaining = (float)settings.focus_duration;
            break;
        case TIMER_SHORT_BREAK:
            timer_seconds_remaining = (float)settings.short_break_duration;
            break;
        case TIMER_LONG_BREAK:
            timer_seconds_remaining = (float)settings.long_break_duration;
            break;
    }
    
    const char *timer_type_str = "";
    switch (type) {
        case TIMER_FOCUS:
            timer_type_str = "Focus session";
            break;
        case TIMER_SHORT_BREAK:
            timer_type_str = "Short break";
            break;
        case TIMER_LONG_BREAK:
            timer_type_str = "Long break";
            break;
    }
    
    if (type == TIMER_FOCUS && task_id >= 0) {
        int index = find_task_by_id(task_id);
        if (index >= 0) {
            snprintf(status_message, sizeof(status_message), "%s started for: %s", 
                     timer_type_str, tasks[index].title);
        }
    } else {
        snprintf(status_message, sizeof(status_message), "%s started!", timer_type_str);
    }
}

void stop_timer(void) {
    timer_running = 0;
    timer_paused = 0;
    timer_seconds_remaining = 0.0f;
    timer_paused_at = 0.0f;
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

void start_break_timer(TimerType break_type) {
    if (break_type == TIMER_SHORT_BREAK || break_type == TIMER_LONG_BREAK) {
        start_timer(-1, break_type);
    }
}

void update_timer(void) {
    if (!timer_running || timer_paused) return;
    
    timer_seconds_remaining -= GetFrameTime();
    
    if (timer_seconds_remaining <= 0.0f) {
        // Timer completed
        timer_running = 0;
        timer_seconds_remaining = 0.0f;
        
        // Play notification sound
        PlaySound(notification_sound);
        
        if (current_timer_type == TIMER_FOCUS) {
            // Find task and increment sessions
            for (int i = 0; i < task_count; i++) {
                if (tasks[i].id == current_task_id) {
                    tasks[i].completed_sessions++;
                    save_tasks();
                    break;
                }
            }
            
            // Increment session count for break determination
            session_count_for_break++;
            
            // Determine which break to offer
            TimerType next_break;
            
            if (session_count_for_break >= settings.sessions_until_long_break) {
                next_break = TIMER_LONG_BREAK;
                snprintf(status_message, sizeof(status_message), 
                         "Focus completed! Time for a long break.");
                snprintf(dialog_message, sizeof(dialog_message), 
                         "Focus session complete!\n\nGreat job! Time for a 15-minute long break.");
                session_count_for_break = 0;  // Reset counter
            } else {
                next_break = TIMER_SHORT_BREAK;
                snprintf(status_message, sizeof(status_message), 
                         "Focus completed! Time for a short break.");
                snprintf(dialog_message, sizeof(dialog_message), 
                         "Focus session complete!\n\nWell done! Time for a 5-minute short break.");
            }
            
            // Show completion dialog
            current_dialog = DIALOG_FOCUS_COMPLETE;
            
            // Auto-start breaks if enabled
            if (settings.auto_start_breaks) {
                start_break_timer(next_break);
            }
        } else {
            // Break completed
            const char *break_type = (current_timer_type == TIMER_SHORT_BREAK) ? 
                                     "Short break" : "Long break";
            snprintf(status_message, sizeof(status_message), 
                     "%s completed! Ready to focus again.", break_type);
            snprintf(dialog_message, sizeof(dialog_message), 
                     "Break complete!\n\n%s is over. Ready to focus again?", break_type);
            current_dialog = DIALOG_BREAK_COMPLETE;
        }
    }
}

// ============================================================================
// UI DRAWING FUNCTIONS

void draw_main_screen(void) {
    // Title
    DrawTextEx(customFont, "Pomodoro Focus Timer", (Vector2){30, 15}, 46, 1.5f, DARKBLUE);
    
    // Timer Display
    int minutes = (int)timer_seconds_remaining / 60;
    int seconds = (int)timer_seconds_remaining % 60;
    char timer_text[32];
    snprintf(timer_text, sizeof(timer_text), "%02d:%02d", minutes, seconds);
    
    // Transparent timer background with border
    DrawRectangle(30, 70, 940, 130, (Color){240, 240, 240, 100});
    DrawRectangleLines(30, 70, 940, 130, timer_running ? RED : GRAY);
    Vector2 timerSize = MeasureTextEx(customFont, timer_text, 90, 3);
    DrawTextEx(customFont, timer_text, (Vector2){WINDOW_WIDTH / 2 - timerSize.x / 2, 95}, 90, 3, timer_running ? RED : DARKGRAY);
    
    // Progress bar (transparent style)
    float progress = 0.0f;
    if (timer_running) {
        int total_duration;
        switch (current_timer_type) {
            case TIMER_FOCUS:
                total_duration = settings.focus_duration;
                break;
            case TIMER_SHORT_BREAK:
                total_duration = settings.short_break_duration;
                break;
            case TIMER_LONG_BREAK:
                total_duration = settings.long_break_duration;
                break;
            default:
                total_duration = settings.focus_duration;
        }
        progress = 1.0f - (timer_seconds_remaining / total_duration);
    }
    
    // Custom transparent progress bar
    Rectangle progressBarBounds = {40, 175, 920, 15};
    DrawRectangle(progressBarBounds.x, progressBarBounds.y, progressBarBounds.width, progressBarBounds.height, (Color){200, 200, 200, 80});
    DrawRectangle(progressBarBounds.x, progressBarBounds.y, progressBarBounds.width * progress, progressBarBounds.height, timer_running ? (Color){255, 100, 100, 200} : (Color){100, 149, 237, 150});
    DrawRectangleLines(progressBarBounds.x, progressBarBounds.y, progressBarBounds.width, progressBarBounds.height, GRAY);
    
    // Status message
    DrawTextEx(customFont, status_message, (Vector2){40, 205}, 22, 0.8f, DARKGREEN);
    
    // Control buttons (larger)
    Rectangle btn_rect = {30, 240, 180, 50};
    
    // Start/Stop button (toggles timer on/off)
    bool session_active = (timer_running == 1 || timer_paused == 1);
    if (GuiButton(btn_rect, session_active ? "Stop Session" : "Start Session")) {
        if (session_active) {
            // Stop the timer completely
            stop_timer();
        } else {
            // Start new session
            if (selected_task_index >= 0 && selected_task_index < task_count) {
                start_timer(tasks[selected_task_index].id, TIMER_FOCUS);
            }
        }
    }
    
    btn_rect.x += 190;
    // Pause/Resume button - only show when session is active
    if (session_active) {
        if (GuiButton(btn_rect, timer_paused ? "Resume" : "Pause")) {
            if (timer_paused) {
                resume_timer();
            } else if (timer_running) {
                pause_timer();
            }
        }
    } else {
        // Disabled button when no session
        GuiDisable();
        GuiButton(btn_rect, "Pause");
        GuiEnable();
    }
    
    btn_rect.x += 190;
    if (GuiButton(btn_rect, "Add Task")) {
        current_screen = SCREEN_ADD_TASK;
        memset(input_title, 0, sizeof(input_title));
        input_priority = 0;
        input_sessions = 1;
        dropdown_edit_mode_add = false;  // Reset dropdown state
    }
    
    btn_rect.x += 190;
    if (GuiButton(btn_rect, "Edit Task")) {
        if (selected_task_index >= 0 && selected_task_index < task_count) {
            current_screen = SCREEN_EDIT_TASK;
            edit_task_index = selected_task_index;
            strncpy(input_title, tasks[selected_task_index].title, sizeof(input_title) - 1);
            input_priority = tasks[selected_task_index].priority - 1;
            input_sessions = tasks[selected_task_index].estimated_sessions;
            dropdown_edit_mode_edit = false;  // Reset dropdown state
        }
    }
    
    btn_rect.x += 190;
    if (GuiButton(btn_rect, "Settings")) {
        current_screen = SCREEN_SETTINGS;
        settings_focus_min = settings.focus_duration / 60;
        settings_short_min = settings.short_break_duration / 60;
        settings_long_min = settings.long_break_duration / 60;
        settings_sessions = settings.sessions_until_long_break;
        settings_auto_breaks = settings.auto_start_breaks;
    }
    
    // Task management buttons (second row)
    btn_rect = (Rectangle){30, 300, 180, 50};
    
    if (GuiButton(btn_rect, "Delete Task")) {
        if (selected_task_index >= 0 && selected_task_index < task_count) {
            // Remove task
            for (int i = selected_task_index; i < task_count - 1; i++) {
                tasks[i] = tasks[i + 1];
            }
            task_count--;
            selected_task_index = -1;
            save_tasks();
            snprintf(status_message, sizeof(status_message), "Task deleted.");
        }
    }
    
    btn_rect.x += 190;
    if (GuiButton(btn_rect, "Mark Complete")) {
        if (selected_task_index >= 0 && selected_task_index < task_count) {
            tasks[selected_task_index].is_completed = 1;
            save_tasks();
            snprintf(status_message, sizeof(status_message), "Task marked as complete!");
        }
    }
    
    btn_rect.x += 190;
    if (GuiButton(btn_rect, "Export CSV")) {
        export_to_csv();
        snprintf(status_message, sizeof(status_message), "Tasks exported to %s", REPORT_FILE);
    }
    
    // Task list header
    DrawTextEx(customFont, "Active Tasks", (Vector2){30, 365}, 30, 1.2f, DARKBLUE);
    DrawTextEx(customFont, "Priority | Title | Sessions", (Vector2){40, 400}, 20, 0.8f, DARKGRAY);
    DrawLine(30, 425, 970, 425, GRAY);
    
    // Active tasks list
    int y_pos = 435;
    int visible_tasks = 0;
    int max_visible = 5;  // Show fewer active tasks to make room for completed
    
    for (int i = scroll_index; i < task_count && visible_tasks < max_visible; i++) {
        if (tasks[i].is_completed) continue;  // Skip completed for this section
        
        Color text_color = BLACK;
        Color bg_color = RAYWHITE;
        
        if (i == selected_task_index) {
            bg_color = SKYBLUE;
            DrawRectangle(30, y_pos - 2, 940, 35, bg_color);
        }
        
        // Check if clicked
        Rectangle task_rect = {30, y_pos - 2, 940, 35};
        if (CheckCollisionPointRec(GetMousePosition(), task_rect) && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
            selected_task_index = i;
        }
        
        // Draw task info
        const char* priority_names[] = {"", "High", "Medium", "Low"};
        char task_line[256];
        snprintf(task_line, sizeof(task_line), "%s | %s | %d/%d", 
                 priority_names[tasks[i].priority],
                 tasks[i].title,
                 tasks[i].completed_sessions,
                 tasks[i].estimated_sessions);
        
        DrawTextEx(customFont, task_line, (Vector2){40, y_pos}, 20, 0.8f, text_color);
        
        y_pos += 37;
        visible_tasks++;
    }
    
    // Completed tasks section
    DrawLine(30, y_pos + 10, 970, y_pos + 10, GRAY);
    DrawTextEx(customFont, "Completed Tasks", (Vector2){30, y_pos + 20}, 24, 1.0f, DARKGREEN);
    
    y_pos += 60;
    int completed_shown = 0;
    int max_completed = 3;
    
    for (int i = 0; i < task_count && completed_shown < max_completed; i++) {
        if (!tasks[i].is_completed) continue;  // Only show completed
        
        // Highlight if selected
        if (i == selected_task_index) {
            DrawRectangle(30, y_pos - 2, 940, 32, SKYBLUE);
        }
        
        // Check if clicked - allow selection of completed tasks
        Rectangle task_rect = {30, y_pos - 2, 940, 32};
        if (CheckCollisionPointRec(GetMousePosition(), task_rect) && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
            selected_task_index = i;
        }
        
        // Draw completed task with strikethrough effect
        const char* priority_names[] = {"", "High", "Medium", "Low"};
        char task_line[256];
        snprintf(task_line, sizeof(task_line), "%s | %s | %d/%d [DONE]", 
                 priority_names[tasks[i].priority],
                 tasks[i].title,
                 tasks[i].completed_sessions,
                 tasks[i].estimated_sessions);
        
        DrawTextEx(customFont, task_line, (Vector2){40, y_pos}, 18, 0.7f, DARKGRAY);
        // Strikethrough line
        Vector2 textSize = MeasureTextEx(customFont, task_line, 18, 0.7f);
        DrawLine(40, y_pos + 10, 40 + textSize.x, y_pos + 10, GRAY);
        
        y_pos += 33;
        completed_shown++;
    }
    
    // Draw dialog box if active
    if (current_dialog != DIALOG_NONE) {
        // Semi-transparent overlay
        DrawRectangle(0, 0, WINDOW_WIDTH, WINDOW_HEIGHT, (Color){0, 0, 0, 150});
        
        // Dialog box
        Rectangle dialog_box = {200, 200, 600, 300};
        DrawRectangle(dialog_box.x, dialog_box.y, dialog_box.width, dialog_box.height, WHITE);
        DrawRectangleLines(dialog_box.x, dialog_box.y, dialog_box.width, dialog_box.height, DARKBLUE);
        
        // Dialog title
        const char* title = (current_dialog == DIALOG_FOCUS_COMPLETE) ? "Session Complete!" : "Break Complete!";
        Color title_color = (current_dialog == DIALOG_FOCUS_COMPLETE) ? (Color){34, 139, 34, 255} : (Color){70, 130, 180, 255};
        Vector2 title_size = MeasureTextEx(customFont, title, 44, 1.2f);
        DrawTextEx(customFont, title, 
                   (Vector2){dialog_box.x + (dialog_box.width - title_size.x) / 2, dialog_box.y + 30}, 
                   44, 1.2f, title_color);
        
        // Dialog message (multi-line support)
        char line1[128], line2[128];
        sscanf(dialog_message, "%[^\n]\n\n%[^\n]", line1, line2);
        
        Vector2 msg1_size = MeasureTextEx(customFont, line1, 26, 0.9f);
        DrawTextEx(customFont, line1, 
                   (Vector2){dialog_box.x + (dialog_box.width - msg1_size.x) / 2, dialog_box.y + 110}, 
                   26, 0.9f, DARKGRAY);
        
        Vector2 msg2_size = MeasureTextEx(customFont, line2, 26, 0.9f);
        DrawTextEx(customFont, line2, 
                   (Vector2){dialog_box.x + (dialog_box.width - msg2_size.x) / 2, dialog_box.y + 150}, 
                   26, 0.9f, DARKGRAY);
        
        // OK button
        Rectangle btn_ok = {dialog_box.x + (dialog_box.width - 150) / 2, dialog_box.y + 220, 150, 50};
        if (GuiButton(btn_ok, "OK")) {
            current_dialog = DIALOG_NONE;
        }
        
        // Also allow dismissing with ESC key
        if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_ENTER)) {
            current_dialog = DIALOG_NONE;
        }
    }
}

void draw_add_task_screen(void) {
    DrawTextEx(customFont, "Add New Task", (Vector2){30, 20}, 44, 1.5f, DARKBLUE);
    
    // Title input
    draw_label("Task Title:", 60, 100, 26);
    Rectangle textBoxBounds = {60, 140, 700, 50};
    GuiTextBox(textBoxBounds, input_title, 99, true);
    
    // Priority dropdown
    draw_label("Priority:", 60, 220, 26);
    Rectangle dropdownBounds = {60, 260, 250, 50};
    if (GuiDropdownBox(dropdownBounds, "High;Medium;Low", &input_priority, dropdown_edit_mode_add)) {
        dropdown_edit_mode_add = !dropdown_edit_mode_add;
    }
    
    // Sessions spinner
    draw_label("Estimated Sessions:", 60, 340, 26);
    GuiSpinner((Rectangle){60, 380, 250, 50}, NULL, &input_sessions, 1, 99, false);
    
    // Buttons
    Rectangle btnCancel = {60, 480, 180, 50};
    Rectangle btnSubmit = {260, 480, 180, 50};
    
    if (GuiButton(btnCancel, "Cancel")) {
        current_screen = SCREEN_MAIN;
        dropdown_edit_mode_add = false;
    }
    
    if (GuiButton(btnSubmit, "Add Task")) {
        if (strlen(input_title) > 0 && task_count < MAX_TASKS) {
            Task new_task;
            new_task.id = (task_count == 0) ? 1 : tasks[task_count - 1].id + 1;
            strncpy(new_task.title, input_title, sizeof(new_task.title) - 1);
            new_task.priority = input_priority + 1;
            new_task.estimated_sessions = input_sessions;
            new_task.completed_sessions = 0;
            new_task.is_completed = 0;
            
            tasks[task_count++] = new_task;
            sort_tasks_by_priority();
            save_tasks();
            
            current_screen = SCREEN_MAIN;
            dropdown_edit_mode_add = false;
            snprintf(status_message, sizeof(status_message), "Task added successfully!");
        }
    }
}

void draw_edit_task_screen(void) {
    DrawTextEx(customFont, "Edit Task", (Vector2){30, 20}, 44, 1.5f, DARKBLUE);
    
    if (edit_task_index < 0 || edit_task_index >= task_count) {
        current_screen = SCREEN_MAIN;
        return;
    }
    
    // Title input
    draw_label("Task Title:", 60, 100, 26);
    Rectangle textBoxBounds = {60, 140, 700, 50};
    GuiTextBox(textBoxBounds, input_title, 99, true);
    
    // Priority dropdown
    draw_label("Priority:", 60, 220, 26);
    Rectangle dropdownBounds = {60, 260, 250, 50};
    if (GuiDropdownBox(dropdownBounds, "High;Medium;Low", &input_priority, dropdown_edit_mode_edit)) {
        dropdown_edit_mode_edit = !dropdown_edit_mode_edit;
    }
    
    // Sessions spinner
    draw_label("Estimated Sessions:", 60, 340, 26);
    GuiSpinner((Rectangle){60, 380, 250, 50}, NULL, &input_sessions, 1, 99, false);
    
    // Buttons
    Rectangle btnCancel = {60, 480, 180, 50};
    Rectangle btnSubmit = {260, 480, 180, 50};
    
    if (GuiButton(btnCancel, "Cancel")) {
        current_screen = SCREEN_MAIN;
        edit_task_index = -1;
        dropdown_edit_mode_edit = false;
    }
    
    if (GuiButton(btnSubmit, "Save Changes")) {
        if (strlen(input_title) > 0) {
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
}

void draw_settings_screen(void) {
    DrawTextEx(customFont, "Settings", (Vector2){30, 20}, 44, 1.5f, DARKBLUE);
    
    // Duration settings
    draw_setting_spinner("Focus Duration (minutes):", &settings_focus_min, 1, 240, 100);
    draw_setting_spinner("Short Break Duration (minutes):", &settings_short_min, 1, 240, 210);
    draw_setting_spinner("Long Break Duration (minutes):", &settings_long_min, 1, 240, 320);
    draw_setting_spinner("Sessions Until Long Break:", &settings_sessions, 2, 10, 430);
    
    // Auto-start breaks checkbox
    draw_label("Auto-start Breaks:", 60, 540, 26);
    GuiCheckBox((Rectangle){60, 580, 25, 25}, NULL, &settings_auto_breaks);
    
    // Buttons
    if (GuiButton((Rectangle){60, 640, 180, 50}, "Cancel")) {
        current_screen = SCREEN_MAIN;
    }
    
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
// FILE I/O & UTILITY FUNCTIONS

void load_tasks(void) {
    FILE *file = fopen(DATA_FILE, "rb");
    if (file == NULL) {
        return;  // File doesn't exist yet
    }
    
    fread(&task_count, sizeof(int), 1, file);
    fread(tasks, sizeof(Task), task_count, file);
    fclose(file);
}

void save_tasks(void) {
    FILE *file = fopen(DATA_FILE, "wb");
    if (file == NULL) {
        fprintf(stderr, "Error: Could not save tasks to file.\n");
        return;
    }
    
    fwrite(&task_count, sizeof(int), 1, file);
    fwrite(tasks, sizeof(Task), task_count, file);
    fclose(file);
}

void load_settings(void) {
    FILE *file = fopen(SETTINGS_FILE, "rb");
    if (file == NULL) {
        return;  // Use defaults
    }
    
    fread(&settings, sizeof(Settings), 1, file);
    fclose(file);
}

void save_settings(void) {
    FILE *file = fopen(SETTINGS_FILE, "wb");
    if (file == NULL) {
        fprintf(stderr, "Error: Could not save settings to file.\n");
        return;
    }
    
    fwrite(&settings, sizeof(Settings), 1, file);
    fclose(file);
}

void export_to_csv(void) {
    FILE *file = fopen(REPORT_FILE, "w");
    if (file == NULL) {
        fprintf(stderr, "Error: Could not create CSV file.\n");
        return;
    }
    
    fprintf(file, "ID,Title,Priority,Estimated Sessions,Completed Sessions,Status\n");
    
    const char* priority_names[] = {"", "High", "Medium", "Low"};
    for (int i = 0; i < task_count; i++) {
        fprintf(file, "%d,\"%s\",%s,%d,%d,%s\n",
                tasks[i].id,
                tasks[i].title,
                priority_names[tasks[i].priority],
                tasks[i].estimated_sessions,
                tasks[i].completed_sessions,
                tasks[i].is_completed ? "Completed" : "In Progress");
    }
    
    fclose(file);
}

int find_task_by_id(int id) {
    for (int i = 0; i < task_count; i++) {
        if (tasks[i].id == id) {
            return i;
        }
    }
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
