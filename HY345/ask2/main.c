#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>
#include <time.h>
#include <string.h>

//#define NUM_STUDENTS 5
#define N 4
#define TRAVEL_TIME 10

typedef enum {
    CSD,
    PH,
    CH,
    MATH
} Department;

typedef struct Student {
    int AM;
    Department department;
    int priority;
} Student;

typedef struct student_list {
    Student student;
    struct student_list *next;
} student_list;

void destroy_list(student_list *head);

student_list *stop_A = NULL, *stop_B = NULL, *bus = NULL, *university = NULL;
pthread_mutex_t stop_A_mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t stop_B_mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t bus_mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t print_mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t all_students_arrived = PTHREAD_COND_INITIALIZER;

int students_arrived = 0;
int students_waiting_stopB = 0;
int students_completed = 0;
int NUM_STUDENTS;

const char* department_to_string(Department dept) {
    switch (dept) {
        case CSD: return "CSD";
        case PH: return "Physics";
        case CH: return "Chemistry";
        case MATH: return "Math";
        default: return "UNKNOWN";
    }
}

void remove_from_list(student_list **head, int AM) {
    student_list *current = *head;
    student_list *prev = NULL;

    while (current != NULL && current->student.AM != AM) {
        prev = current;
        current = current->next;
    }

    if (current != NULL) {
        if (prev == NULL) {
            *head = current->next;
        } else {
            prev->next = current->next;
        }
        free(current);
    }
}

void add_student_to_list(student_list **head, Student student) {
    student_list *new_node = (student_list *)malloc(sizeof(student_list));
    new_node->student = student;
    new_node->next = NULL;

    if (*head == NULL) {
        *head = new_node;
    } else {
        student_list *temp = *head;
        while (temp->next != NULL) {
            temp = temp->next;
        }
        temp->next = new_node;
    }
}

void print_list(student_list *head) {
    if (head == NULL) {
        printf("\n");
        return;
    }

    student_list *temp = head;
    while (temp != NULL) {
        printf("[%d, %s]", temp->student.AM, department_to_string(temp->student.department));
        if (temp->next != NULL) printf(" ");
        temp = temp->next;
    }
    printf("\n");
}

void status() {
    printf("Stop A: ");
    print_list(stop_A);
    printf("Bus: ");
    print_list(bus);
    printf("University: ");
    print_list(university);
    printf("Stop B: ");
    print_list(stop_B);
    printf("\n");
}

void *student_study(void *arg) {
    Student *student = (Student *)arg;
    int study_time = (rand() % 11) + 5;

    printf("Student %d (%s) went to University.\n",
           student->AM, department_to_string(student->department));
    printf("\n");
    pthread_mutex_lock(&print_mutex);
    status();
    printf("\n");
    pthread_mutex_unlock(&print_mutex);

    sleep(study_time);

    pthread_mutex_lock(&print_mutex);
    printf("Student %d (%s) studied for %d seconds, and now is heading to stop B.\n",
           student->AM, department_to_string(student->department), study_time);
    printf("\n");
    pthread_mutex_unlock(&print_mutex);

    pthread_mutex_lock(&bus_mutex);
    remove_from_list(&university, student->AM);
    pthread_mutex_unlock(&bus_mutex);

    pthread_mutex_lock(&stop_B_mutex);
    add_student_to_list(&stop_B, *student);
    students_waiting_stopB++;
    pthread_mutex_unlock(&stop_B_mutex);

    pthread_mutex_lock(&print_mutex);
    status();
    printf("\n");
    pthread_mutex_unlock(&print_mutex);

    free(student);
    pthread_exit(NULL);
}

void *bus_thread(void *arg) {
    pthread_mutex_lock(&stop_A_mutex);     // Wait for all students to arrive before starting bus

    while (students_arrived < NUM_STUDENTS) {
        pthread_cond_wait(&all_students_arrived, &stop_A_mutex);
    }
    pthread_mutex_unlock(&stop_A_mutex);

    while (1) {
        pthread_mutex_lock(&stop_A_mutex);
        student_list *prev = NULL, *curr = stop_A;
        int bus_count = 0;
        int department_counts[4] = {0};

        int quota_per_dept = (N < 4) ? 1 : N / 4;

        while (curr != NULL && bus_count < N) {
            Department dept = curr->student.department;
            if (department_counts[dept] < quota_per_dept) {
                printf("Student %d (%s) boarded to the bus.\n",
                       curr->student.AM, department_to_string(dept));

                student_list *boarding_student = curr;

                if (prev == NULL) {
                    stop_A = curr->next;
                } else {
                    prev->next = curr->next;
                }
                curr = curr->next;

                boarding_student->next = bus;
                bus = boarding_student;

                pthread_mutex_lock(&print_mutex);
                status();
                pthread_mutex_unlock(&print_mutex);

                bus_count++;
                department_counts[dept]++;
            } else {
                printf("Student %d (%s) cannot enter the bus\n",
                       curr->student.AM, department_to_string(curr->student.department));
                prev = curr;
                curr = curr->next;
            }
        }
        pthread_mutex_unlock(&stop_A_mutex);

        if (bus_count > 0) { // Travel to university and drop off students
            printf("Bus is on the way to University...!\n");
            sleep(TRAVEL_TIME);
            printf("Bus arrived at University!\n");
            pthread_mutex_lock(&print_mutex);
            status();
            pthread_mutex_unlock(&print_mutex);

            pthread_mutex_lock(&bus_mutex);
            student_list *temp = bus;
            bus = NULL;

            while (temp != NULL) {
                printf("Student %d (%s) got off the bus and is going to the University.\n",
                       temp->student.AM, department_to_string(temp->student.department));

                add_student_to_list(&university, temp->student);

                pthread_mutex_lock(&print_mutex);
                status();
                pthread_mutex_unlock(&print_mutex);

                pthread_t study_thread;
                Student *student_copy = malloc(sizeof(Student));
                *student_copy = temp->student;
                if (pthread_create(&study_thread, NULL, student_study, (void *)student_copy) != 0) {
                    perror("Failed to create study thread");
                    free(student_copy);
                }
                pthread_detach(study_thread);

                student_list *next_student = temp->next;
                free(temp);
                temp = next_student;
            }
            pthread_mutex_unlock(&bus_mutex);
        }

        pthread_mutex_lock(&stop_B_mutex);
        if (students_waiting_stopB > 0) {
            printf("Bus is picking up students from Stop B to take them to Stop A.\n");
            student_list *temp_b = stop_B;
            stop_B = NULL;
            students_waiting_stopB = 0;

            // Add students to bus list with boarding messages
            while (temp_b != NULL) {
                student_list *next = temp_b->next;
                printf("Student %d (%s) boarded to the bus.\n",
                       temp_b->student.AM, department_to_string(temp_b->student.department));

                temp_b->next = bus;
                bus = temp_b;

                pthread_mutex_lock(&print_mutex);
                status();
                pthread_mutex_unlock(&print_mutex);

                temp_b = next;
            }

            pthread_mutex_unlock(&stop_B_mutex);

            sleep(TRAVEL_TIME);

            printf("Bus arrived to Stop A\n");

            pthread_mutex_lock(&bus_mutex);
            temp_b = bus;
            bus = NULL;
            pthread_mutex_unlock(&bus_mutex);

            while (temp_b != NULL) {
                printf("Student %d (%s) went home.\n",
                       temp_b->student.AM, department_to_string(temp_b->student.department));

                students_completed++;

                pthread_mutex_lock(&print_mutex);
                status();
                pthread_mutex_unlock(&print_mutex);

                student_list *next_student = temp_b->next;
                free(temp_b);
                temp_b = next_student;
            }

            if (students_completed >= NUM_STUDENTS) {
                printf("All students from stop A went to University and came back!\n");
                break;
            }

            printf("Bus is heading to Stop A\n");
            sleep(TRAVEL_TIME);
        } else {
            pthread_mutex_unlock(&stop_B_mutex);
        }

        if (students_completed >= NUM_STUDENTS) {
            break;
        }
    }
    pthread_exit(NULL);
}

void *student_thread(void *arg) {
    Student *student = (Student *)arg;
    sleep(rand() % 2);

    pthread_mutex_lock(&stop_A_mutex);
    printf("Student %d (%s) created.\n", student->AM, department_to_string(student->department));
    printf("\n");
    add_student_to_list(&stop_A, *student);
    students_arrived++;

    if (students_arrived == NUM_STUDENTS) {
        pthread_cond_signal(&all_students_arrived);
    }

    status();
    pthread_mutex_unlock(&stop_A_mutex);

    return NULL;
}

int main() {
    printf("Enter the number of students:\n");
    scanf("%d", &NUM_STUDENTS);

    pthread_t *student_threads = malloc(NUM_STUDENTS * sizeof(pthread_t));
    pthread_t bus_thread_id;

    if (student_threads == NULL) {
        printf("Failed to allocate memory for student threads\n");
        return 1;
    }

    srand(time(NULL));
// Start bus
    pthread_create(&bus_thread_id, NULL, bus_thread, NULL);

    for (int i = 0; i < NUM_STUDENTS; i++) {
        Student *student = (Student *)malloc(sizeof(Student));
        student->AM = i + 1;
        student->department = rand() % 4;

        if (pthread_create(&student_threads[i], NULL, student_thread, (void *)student) != 0) {
            perror("Failed to create student thread");
            free(student);
            free(student_threads);
            return 1;
        }
    }

    for (int i = 0; i < NUM_STUDENTS; i++) {
        pthread_join(student_threads[i], NULL);
    }

    pthread_join(bus_thread_id, NULL);

    destroy_list(stop_A);
    destroy_list(stop_B);
    destroy_list(bus);
    destroy_list(university);
    pthread_mutex_destroy(&stop_A_mutex);
    pthread_mutex_destroy(&stop_B_mutex);
    pthread_mutex_destroy(&bus_mutex);
    pthread_mutex_destroy(&print_mutex);
    pthread_cond_destroy(&all_students_arrived);

    free(student_threads);
    return 0;
}

void destroy_list(student_list *head) {
    student_list *temp = head;
    while (temp != NULL) {
        student_list *temp2 = temp;
        temp = temp->next;
        free(temp2);
    }
}