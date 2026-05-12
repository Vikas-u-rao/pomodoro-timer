// fileio.h - File I/O functions for data persistence
#ifndef FILEIO_H
#define FILEIO_H

// Load all tasks from binary file (tasks.dat)
void load_tasks(void);

// Save all tasks to binary file (tasks.dat)
void save_tasks(void);

// Load user settings from binary file (settings.dat)
void load_settings(void);

// Save user settings to binary file (settings.dat)
void save_settings(void);

// Export all tasks to CSV file (report.csv)
void export_to_csv(void);

#endif // FILEIO_H
