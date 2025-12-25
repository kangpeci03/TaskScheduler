#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define MAX_TASKS 128							// Max task number
#define MAX_LEN 128								// Max task name length
#define FILE_NAME "Task Scheduler List.txt"		// .txt file name

typedef struct {			// Task structure, Data type
    char task[MAX_LEN];
    int day, month, year;
} Task;

/*------------------------------------------------------------
 * Utility Module
 *------------------------------------------------------------*/

int compareTasks(const void *a, const void *b) {				// Date sorting algorithm
    Task *t1 = (Task *)a;
    Task *t2 = (Task *)b;
    if (t1->year != t2->year) return t1->year - t2->year;
    if (t1->month != t2->month) return t1->month - t2->month;
    return t1->day - t2->day;
}

void loadTasks(Task tasks[], int *count) {					// Read from .txt file
    FILE *file = fopen(FILE_NAME, "r");
    if (!file) {
        file = fopen(FILE_NAME, "w");
        if (!file) {
            printf("Error creating %s.\n", FILE_NAME);
            exit(1);
        }
        fclose(file);
        printf("Created new file: %s\n", FILE_NAME);
        return;
    }
    while (fscanf(file, "%d %d %d %[^\n]",
                  &tasks[*count].day,
                  &tasks[*count].month,
                  &tasks[*count].year,
                  tasks[*count].task) == 4)
        (*count)++;
    fclose(file);
}

void saveTask(Task t) {										// Write to .txt file
    FILE *file = fopen(FILE_NAME, "a");
    if (!file) {
        printf("Error opening file for saving.\n");
        return;
    }
    fprintf(file, "%d %d %d %s\n", t.day, t.month, t.year, t.task);
    fclose(file);
}

void rewriteFile(Task tasks[], int count) {						// File overwrite
    FILE *file = fopen(FILE_NAME, "w");
    if (!file) return;
    for (int i = 0; i < count; i++)
        fprintf(file, "%d %d %d %s\n", tasks[i].day, tasks[i].month, tasks[i].year, tasks[i].task);
    fclose(file);
}

const char* monthName(int m) {									// Month Name
    static const char *names[] = {
        "Invalid", "January", "February", "March", "April", "May", "June",
        "July", "August", "September", "October", "November", "December"
    };
    return (m >= 1 && m <= 12) ? names[m] : "Unknown";
}

int daysBetween(struct tm a, struct tm b) {						// Date comparator
    time_t ta = mktime(&a), tb = mktime(&b);
    double diff = difftime(tb, ta) / (60 * 60 * 24);
    return (int)diff;
}

int isValidDate(int day, int month, int year) {						// Date input validation
    if (year < 1 || month < 1 || month > 12 || day < 1) return 0;

    int daysInMonth[] = { 31,28,31,30,31,30,31,31,30,31,30,31 };

    if ((year % 4 == 0 && year % 100 != 0) || (year % 400 == 0)) daysInMonth[1] = 29;	// Date input / Leap year for February

    if (day > daysInMonth[month - 1]) return 0;
    return 1;
}

/*------------------------------------------------------------
 * Menu Module
 *------------------------------------------------------------*/

void showHelp() {														// Help menu
    printf("\n=== TASK SCHEDULER COMMAND GUIDE ===\n");
    printf("add    - Add a new task with date (DD MM YYYY)\n");
    printf("list   - Show all tasks grouped by time (week/month)\n");
    printf("finish - Remove a finished task by number\n");
    printf("search - Search tasks by date (DD MM YYYY)\n");
    printf("help   - Show this help menu\n");
    printf("exit   - Quit the program\n");
}

void listTasks(Task tasks[], int count) {				// list menu
    if (count == 0) {
        printf("No tasks available.\n");
        return;
    }

    qsort(tasks, count, sizeof(Task), compareTasks);

    time_t now = time(NULL);
    struct tm *today = localtime(&now);

    printf("\n=== THIS WEEK ===\n");				// List / This week section
    int hasThisWeek = 0, hasNextWeek = 0;

    for (int i = 0; i < count; i++) {
        struct tm taskDate = {0};
        taskDate.tm_mday = tasks[i].day;
        taskDate.tm_mon = tasks[i].month - 1;
        taskDate.tm_year = tasks[i].year - 1900;
        int diff = daysBetween(*today, taskDate);

        if (diff >= 0 && diff <= 7) {
            const char *label = "";
            if (diff < 0) label = "\x1b[31m[OVERDUE]\x1b[0m";
            else if (diff <= 1) label = "\x1b[33m[URGENT]\x1b[0m";
            else label = "\x1b[32m[SCHEDULED]\x1b[0m";
            printf("  [%d] %02d - %s %s\n",
                   i + 1, tasks[i].day, tasks[i].task, label);
            hasThisWeek = 1;
        }
    }
    if (!hasThisWeek) printf("  (No tasks this week)\n");

    printf("\n=== NEXT WEEK ===\n");					// List / Next week section
    for (int i = 0; i < count; i++) {
        struct tm taskDate = {0};
        taskDate.tm_mday = tasks[i].day;
        taskDate.tm_mon = tasks[i].month - 1;
        taskDate.tm_year = tasks[i].year - 1900;
        int diff = daysBetween(*today, taskDate);

        if (diff > 7 && diff <= 14) {
            printf("  [%d] %02d - %s\n",
                   i + 1, tasks[i].day, tasks[i].task);
            hasNextWeek = 1;
        }
    }
    if (!hasNextWeek) printf("  (No tasks next week)\n");

    printf("\n=== TASKS BY MONTH ===\n");					// List / Task sorted by month
    int prevMonth = -1, prevYear = -1;
    for (int i = 0; i < count; i++) {
        if (tasks[i].month != prevMonth || tasks[i].year != prevYear) {
            printf("\n%s %d\n", monthName(tasks[i].month), tasks[i].year);
            prevMonth = tasks[i].month;
            prevYear = tasks[i].year;
        }

        struct tm taskDate = {0};
        taskDate.tm_mday = tasks[i].day;
        taskDate.tm_mon = tasks[i].month - 1;
        taskDate.tm_year = tasks[i].year - 1900;
        int diff = daysBetween(*today, taskDate);

        const char *label = "";
        if (diff < 0) label = "\x1b[31m[OVERDUE]\x1b[0m";
        else if (diff <= 1) label = "\x1b[33m[URGENT]\x1b[0m";
        else label = "\x1b[32m[SCHEDULED]\x1b[0m";

        printf("  [%d] %02d - %s %s\n", i + 1, tasks[i].day, tasks[i].task, label);
    }
}

void searchByDate(Task tasks[], int count) {			// Search Menu
    int d, m, y, found = 0;
    printf("Enter date to search (DD MM YYYY): ");
    scanf("%d %d %d", &d, &m, &y);

    printf("\n=== SEARCH RESULTS for %02d/%02d/%04d ===\n", d, m, y);

    for (int i = 0; i < count; i++) {
        if (tasks[i].day == d && tasks[i].month == m && tasks[i].year == y) {
            printf("  [%d] %s\n", i + 1, tasks[i].task);
            found = 1;
        }
    }

    if (!found) {
        printf("  (No tasks found on this date)\n");
    }
}

/*------------------------------------------------------------
 * Main Module
 *------------------------------------------------------------*/

int main() {
    Task tasks[MAX_TASKS];
    int count = 0;
    char command[10];

    loadTasks(tasks, &count);
    printf("====================================\n");
    printf("This program lets you manage and sort your tasks by date.\n");
    printf("You can add, list, finish, and search tasks easily.\n");
    printf("Tasks close to the deadline are [URGENT],\n");
    printf("and overdue tasks are [OVERDUE].\n");
    printf("====================================\n");
    printf("\nLoaded %d tasks from file.", count);
    printf("\nType 'help' for command list.\n");

    while (1) {
        printf("\nEnter command (add/list/finish/search/help/exit): ");
        scanf("%s", command);

        if (strcmp(command, "add") == 0) {			//Add menu
            if (count >= MAX_TASKS) {
                printf("Task list full!\n");
                continue;
            }

            printf("Enter task Name: ");
            getchar();
            fgets(tasks[count].task, MAX_LEN, stdin);
            tasks[count].task[strcspn(tasks[count].task, "\n")] = 0;

            int valid = 0;								// Date validation loop
            while (!valid) {
                printf("Enter date (DD MM YYYY): ");
                scanf("%d %d %d", &tasks[count].day, &tasks[count].month, &tasks[count].year);
                if (isValidDate(tasks[count].day, tasks[count].month, tasks[count].year)) valid = 1;
                else printf("Invalid date! Please enter a valid calendar date.\n");
            }

            saveTask(tasks[count]);
            count++;
            printf("Task added and saved!\n");
        }

        else if (strcmp(command, "list") == 0) {				// List menu
        	printf("\n------------------------------------\n");
            listTasks(tasks, count);
            printf("\n------------------------------------\n");
        }

        else if (strcmp(command, "finish") == 0) {				// Finish menu
            int num;
            printf("Enter task number to mark done: ");
            scanf("%d", &num);

            if (num < 1 || num > count) {
                printf("Invalid task number!\n");
            } else {
                printf("Removed task: %s\n", tasks[num - 1].task);
                for (int i = num - 1; i < count - 1; i++)
                    tasks[i] = tasks[i + 1];
                count--;
                rewriteFile(tasks, count);
                printf("Task #%d removed and file updated!\n", num);
            }
        }

        else if (strcmp(command, "search") == 0) {			// Search menu
            searchByDate(tasks, count);
        }

        else if (strcmp(command, "help") == 0) {			// Help Menu
            showHelp();
        }

        else if (strcmp(command, "exit") == 0) {			//Terminator
            printf("Goodbye!\n");
            break;
        }

        else {
            printf("Invalid command! Type 'help' to see available commands.\n");
        }
    }

    return 0;
}