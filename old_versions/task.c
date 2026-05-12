// task.c - Task management implementation
#include "task.h"
#include "types.h"

// Find a task by its unique ID and return its index (-1 if not found)
int find_task_by_id(int id) {
    for (int i = 0; i < task_count; i++)
        if (tasks[i].id == id) return i;
    return -1;
}

// Sort tasks by priority (1=High, 2=Medium, 3=Low) using bubble sort
// High priority tasks appear first in the list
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
