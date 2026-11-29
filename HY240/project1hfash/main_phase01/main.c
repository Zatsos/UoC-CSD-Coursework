/*
 * ============================================
 * file: main.c
 * @Author John Malliotakis (jmal@csd.uoc.gr)
 * @Version 23/10/2023
 *
 * @e-mail hy240@csd.uoc.gr
 *
 * @brief Main function
 *        for CS240 Project Phase 1,
 *        Winter Semester 2023-2024
 * @see   Compile using supplied Makefile by running: make
 * ============================================
 */
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include "streaming_service.h"
/* Maximum input line size */
#define MAX_LINE 1024
/* 
 * Uncomment the following line to
 * enable debugging prints
 * or comment to disable it
 */
/* #define DEBUG */
#ifdef DEBUG
#define DPRINT(...) fprintf(stderr, __VA_ARGS__);
#else
#define DPRINT(...)
#endif /* DEBUG */
#define CATEGORY_COUNT 6
void init_structures(void)
{
	int i;
	user_list_head = NULL;
	for (i = 0; i < CATEGORY_COUNT; i++) {
        category_table[i] = NULL;
    }
	new_releases_head = NULL;
}
void destroy_structures(void) {
    /* Free new releases list */
    struct new_movie* current_new_movie = new_releases_head;
    while (current_new_movie != NULL) {
        struct new_movie* temp = current_new_movie;
        current_new_movie = current_new_movie->next;
        free(temp);
    }
    new_releases_head = NULL;  /* Ensure the head is set to NULL after freeing*/
    /* Free category table lists */
	int i;
    for (i = 0; i < CATEGORY_COUNT; i++) {
        struct movie* current_movie = category_table[i];
        while (current_movie != NULL) {
            struct movie* temp = current_movie;
            current_movie = current_movie->next;
            free(temp);
        }
        category_table[i] = NULL;  /* Set each category list head to NULL */
    }

    /* Free user list and suggested movies and watch history */
    struct user* current_user = user_list_head; 
    while (current_user != NULL) {
        /* Free suggested movies list */
        struct suggested_movie* current_suggested = current_user->suggestedHead;
        while (current_suggested != NULL) {
            struct suggested_movie* temp_suggested = current_suggested;
            current_suggested = current_suggested->next;
            free(temp_suggested);
        }
        /* Free watch history */
        struct movie* current_history = current_user->watchHistory;
        while (current_history != NULL) {
            struct movie* temp_history = current_history;
            current_history = current_history->next;
            free(temp_history);
        }
        /* Free the user node  */
        struct user* temp_user = current_user;
        current_user = current_user->next;
        free(temp_user);
    }
    user_list_head = NULL;  /*  set the user list head to NULL */
}
int main(int argc, char *argv[])
{
	FILE *event_file;
	char line_buffer[MAX_LINE];

	if (argc != 2) {
		fprintf(stderr, "Usage: %s <input_file>\n",
				argv[0]);
		exit(EXIT_FAILURE);
	}

	event_file = fopen(argv[1], "r");
	if (!event_file) {
		perror("fopen error for event file open");
		exit(EXIT_FAILURE);
	}
	init_structures();
	while (fgets(line_buffer, MAX_LINE, event_file)) {
		char *trimmed_line;
		char event;
		int uid;
		unsigned mid, year;
		movieCategory_t category1, category2;
		/*
		 * First trim any whitespace
		 * leading the line.
		 */
		trimmed_line = line_buffer;
		while (trimmed_line && isspace(*trimmed_line))
			trimmed_line++;
		if (!trimmed_line)
			continue;
		/* 
		 * Find the event,
		 * or comment starting with #
		 */
		if (sscanf(trimmed_line, "%c", &event) != 1) {
			fprintf(stderr, "Could not parse event type out of input line:\n\t%s",
					trimmed_line);
			fclose(event_file);
			exit(EXIT_FAILURE);
		}

		switch (event) {
			/* Comment, ignore this line */
			case '#':
				break;
            case 'R':
                if (sscanf(trimmed_line, "R %d", &uid) != 1) {
                    fprintf(stderr, "Event R parsing error\n");
                break;
                }
                if(register_user(uid) == 0) {
					register_user(uid); 
                } else {
                    fprintf(stderr, "Error: User with ID %d already exists or malloc failed.\n", uid);
                }
                break; 
			case 'U':
				if (sscanf(trimmed_line, "U %d", &uid) != 1) {
					fprintf(stderr, "Event U parsing error\n");
					break;
				}
				unregister_user(uid);
				printf("U %d\n", uid);

				break;
			case 'A':
				if (sscanf(trimmed_line, "A %u %d %u", &mid, &category1,
							&year) != 3) {
					fprintf(stderr, "Event A parsing error\n");
					break;
				}
				add_new_movie(mid, category1, year);
				break;
			case 'D':
				distribute_new_movies();
				break;
			case 'W':
				if (sscanf(trimmed_line, "W %d %u", &uid, &mid) != 2) {
					fprintf(stderr, "Event W parsing error\n");
					break;
				}
				watch_movie(uid, mid);
				break;
			case 'S':
				if (sscanf(trimmed_line, "S %d", &uid) != 1) {
					fprintf(stderr, "Event S parsing error\n");
					break;
				}
				suggest_movies(uid);
				break;
			case 'F':
				if (sscanf(trimmed_line, "F %d %d %d %u", &uid, &category1,
							&category2, &year) != 4) {
					fprintf(stderr, "Event F parsing error\n");
					break;
				}
				filtered_movie_search(uid, category1, category2, year);
				break;
			case 'T':
				if (sscanf(trimmed_line, "T %u", &mid) != 1) {
					fprintf(stderr, "Event T parsing error\n");
					break;
				}
				take_off_movie(mid);
				break;
			case 'M':
				print_movies();
				break;
			case 'P':
				print_users();
				break;
			default:
				fprintf(stderr, "WARNING: Unrecognized event %c. Continuing...\n",
						event);
				break;
		}
	}
	fclose(event_file);
	destroy_structures();
	return 0;
}