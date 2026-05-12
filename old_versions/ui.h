// ui.h - User interface rendering functions
#ifndef UI_H
#define UI_H

// Helper function to draw text labels
void draw_label(const char* text, float x, float y, float size);

// Draw completion dialog overlay
void draw_dialog(void);

// Draw main screen with timer and task list
void draw_main_screen(void);

// Draw add task screen
void draw_add_task_screen(void);

// Draw edit task screen
void draw_edit_task_screen(void);

// Draw settings screen
void draw_settings_screen(void);

#endif // UI_H
