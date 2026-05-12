// fileio.c - File I/O implementation for data persistence
#include "fileio.h"
#include "types.h"
#include <stdio.h>

// Load all tasks from binary file (tasks.dat)
void load_tasks(void) {
    FILE *file = fopen("tasks.dat", "rb");
    if (file) {
        fread(&task_count, sizeof(int), 1, file);        // Read number of tasks
        fread(tasks, sizeof(Task), task_count, file);    // Read all task data
        fclose(file);
    }
}

// Save all tasks to binary file (tasks.dat)
void save_tasks(void) {
    FILE *file = fopen("tasks.dat", "wb");
    if (file) {
        fwrite(&task_count, sizeof(int), 1, file);       // Write number of tasks
        fwrite(tasks, sizeof(Task), task_count, file);   // Write all task data
        fclose(file);
    }
}

// Load user settings from binary file (settings.dat)
void load_settings(void) {
    FILE *file = fopen("settings.dat", "rb");
    if (file) {
        fread(&settings, sizeof(Settings), 1, file);     // Read settings structure
        fclose(file);
    }
}

// Save user settings to binary file (settings.dat)
void save_settings(void) {
    FILE *file = fopen("settings.dat", "wb");
    if (file) {
        fwrite(&settings, sizeof(Settings), 1, file);    // Write settings structure
        fclose(file);
    }
}

// Export all tasks to CSV file for external analysis (Excel, Google Sheets, etc.)
void export_to_csv(void) {
    FILE *file = fopen("report.csv", "w");
    if (!file) return;
    
    // Write CSV header
    fprintf(file, "ID,Title,Priority,Estimated Sessions,Completed Sessions,Status\n");
    const char* priorities[] = {"", "High", "Medium", "Low"};
    
    // Write each task as a CSV row
    for (int i = 0; i < task_count; i++) {
        fprintf(file, "%d,\"%s\",%s,%d,%d,%s\n",
                tasks[i].id, tasks[i].title, priorities[tasks[i].priority],
                tasks[i].estimated_sessions, tasks[i].completed_sessions,
                tasks[i].is_completed ? "Completed" : "In Progress");
    }
    fclose(file);
}
