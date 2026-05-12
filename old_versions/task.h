// task.h - Task management functions
#ifndef TASK_H
#define TASK_H

// Find a task by its unique ID and return its index (-1 if not found)
int find_task_by_id(int id);

// Sort tasks by priority (1=High, 2=Medium, 3=Low) using bubble sort
void sort_tasks_by_priority(void);

#endif // TASK_H
