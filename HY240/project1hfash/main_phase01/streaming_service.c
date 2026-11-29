#include "streaming_service.h"
#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#define CATEGORY_COUNT 6
struct movie* category_table[CATEGORY_COUNT] = {NULL};
struct new_movie* new_releases_head = NULL;
struct user* user_list_head = NULL;
const char* movieCategoryToString(movieCategory_t category) { /*Assisting function that turns the category enum into string*/
    switch (category) {
        case HORROR: return "Horror";
        case SCIFI: return "Sci-fi";
        case DRAMA: return "Drama";
        case ROMANCE: return "Romance";
        case DOCUMENTARY: return "Documentary";
        case COMEDY: return "Comedy";
        default: return "Unknown";
    }
}
void add_movies_from_category(struct movie* movie_list, struct user* user, unsigned year) { /*Assisting function for adding movies from category*/
    while (movie_list != NULL) {
        if (movie_list->info.year >= year) { /* Check if this movie was released in that year */
            struct suggested_movie* new_suggestion = (struct suggested_movie*)malloc(sizeof(struct suggested_movie));
            if (new_suggestion == NULL) {
                return;
            }
            new_suggestion->info = movie_list->info; 
            new_suggestion->prev = user->suggestedTail; /* Link to the current tail */
            new_suggestion->next = NULL; /* New end of the list */
            if (user->suggestedTail != NULL) {
                user->suggestedTail->next = new_suggestion; /* Link the old tail to the new node */
            } else {
                user->suggestedHead = new_suggestion; /* First suggestion for this user */
            }
            user->suggestedTail = new_suggestion; 
        }
        movie_list = movie_list->next; 
    }
}
void clear_recommended_movies(struct user* usr) {/*Assisting function for the 'U' event. It clears his recommended movies before the user is unregistered from the user list*/
    struct suggested_movie *current = usr->suggestedHead;
    struct suggested_movie *temp;
    while (current != NULL) {
        temp = current;
        current = current->next;
    }
    usr->suggestedHead = NULL;  
    usr->suggestedTail = NULL;
}
void clear_watch_history(struct user* usr) {
    struct movie *current = usr->watchHistory, *temp; /*Assisting function for the 'U' event. Iit clears his watch history before the user is unregistered from the user list*/
    while (current != NULL) {
        temp = current;
        current = current->next;
    }
    usr->watchHistory = NULL;
}
int register_user(int uid){ /*First event. 'R'*/
    struct user* current = user_list_head;
    while (current != NULL) {
        if (current->uid == uid) { 
            return -1; /*Returns -1 if the user already exists*/
        }
        current = current->next;
    }
    struct user* new_user = (struct user*)malloc(sizeof(struct user));
    if (new_user == NULL) {
        return -1; /*Returns -1 if the malloc fails*/
    }
    new_user->uid = uid;
    new_user->suggestedHead = NULL;  /*Setting the suggestedHead,suggestedTail,watchHistory to NULL*/
    new_user->suggestedTail = NULL;
    new_user->watchHistory = NULL;
    new_user->next = user_list_head;
    user_list_head = new_user;
    printf("R %d\n", uid); /*Printing the values according to the given format*/
    printf(" Users = ");
    current = user_list_head;
    while (current != NULL) {
        printf("%d , ", current->uid);
        current = current->next;
    }
    printf("\b\b \nDONE\n");
    return 0;
}
void unregister_user(int uid) { /*Second event. 'U'*/
    struct user *current = user_list_head, *prev = NULL;
    while (current != NULL) {
        if (current->uid == uid) {
            clear_recommended_movies(current);  /*Clearing the recommended movies and watch history of the user that is being unregistered*/
            clear_watch_history(current);
            if (prev == NULL) {
                user_list_head = current->next;
            } else {
                prev->next = current->next;
            }
        }
        prev = current;         
        current = current->next;
    }
}
int add_new_movie(unsigned mid, movieCategory_t category, unsigned year) { /*Third event. 'A'*/
    struct new_movie *new_movie = (struct new_movie*) malloc(sizeof(struct new_movie));
    if (new_movie == NULL) {
        return -1;  /*If malloc fails, return -1*/
    }
    new_movie->info.mid = mid;  /*Setting the movie's info*/
    new_movie->info.year = year;
    new_movie->category = category;
    struct new_movie **tracer = &new_releases_head;
    while (*tracer && (*tracer)->info.mid < mid) {  /*Find the correct position according to the mid*/
        tracer = &(*tracer)->next;
    }
    new_movie->next = *tracer;  /*Insert the new movie into the list*/
    *tracer = new_movie;
    printf("A %u %s %u\n", mid, movieCategoryToString(category), year); /*Printing the values according to the given format*/
    printf("New movies = ");
    struct new_movie* current = new_releases_head;
    while (current) {
        printf("(%u, %s, %u), ", current->info.mid, movieCategoryToString(current->category), current->info.year);
        current = current->next;
    }
    printf("\b\b \nDONE\n");
    return 0;
}
void distribute_new_movies() { /*Fourth event. 'D'*/
    int i;
    while (new_releases_head != NULL) { 
        struct new_movie *movie_to_distribute = new_releases_head; /*Pop the first movie from the new releases list*/
        new_releases_head = new_releases_head->next;
        struct movie **category_list = &category_table[movie_to_distribute->category]; /*Get the correct movie category list based on the movie's category*/
        while (*category_list != NULL && (*category_list)->info.mid < movie_to_distribute->info.mid) { /*Find the correct position for the movie*/
            category_list = &(*category_list)->next;
        }
        struct movie *new_movie_node = (struct movie*) malloc(sizeof(struct movie));
        if (new_movie_node == NULL) { /*If malloc fails continue to the next movie*/
            continue;
        }
        new_movie_node->info = movie_to_distribute->info; /*Set the movie info*/
        new_movie_node->next = *category_list;
        *category_list = new_movie_node;
    }
    new_releases_head = NULL;  /*Reset the new releases head to NULL as its empty*/
    printf("Categorized Movies:\n"); /*Print each one of the movies according to the given format*/
    for (i = 0; i < CATEGORY_COUNT; i++) {
        printf("%s: ", movieCategoryToString(i));
        struct movie* current = category_table[i];
        int position = 1;
        while (current != NULL) {
            printf("%u (%d), ", current->info.mid, position);
            current = current->next;
            position++;
        }
        if (position > 1) {
            printf("\b\b \n");
        } else {
            printf("\n");
        }
    }
    printf("DONE\n");
}
int watch_movie(int uid, unsigned mid) { /*Fifth event. 'W'*/
    struct user* user = user_list_head;
    while (user != NULL && user->uid != uid) { /*Find the user with the given uid*/
        user = user->next;
    }
    if (user == NULL) {
        return -1; /*If the user is not found return -1*/
    }
    struct movie_info* movie_info = NULL;
    int i;
    for (i = 0; i < CATEGORY_COUNT; i++) {  /*Find the movie with the given mid in the category tables*/
        struct movie* current_movie = category_table[i];
        while (current_movie != NULL) {
            if (current_movie->info.mid == mid) {
                movie_info = &current_movie->info;
                break;  /*If the movie is found break the while loop*/
            }
            current_movie = current_movie->next;
        }
        if (movie_info != NULL) {
            break; /*If the movie is found break the for loop*/
        }
    }
    if (movie_info == NULL) {
        return -1; /*If the movie is not found retunr -1*/
    }
    struct movie* new_movie = (struct movie*)malloc(sizeof(struct movie));
    if (new_movie == NULL) {
        return -1; /*If malloc fails return -1 */
    }
    new_movie->info = *movie_info; /*Set the movie info and add it to wathc history*/
    new_movie->next = user->watchHistory;
    user->watchHistory = new_movie;
    printf("User %d watch history: ", uid); /* Print the new watch history ofd the user */
    struct movie* current = user->watchHistory;
    int count = 0;
    while (current != NULL) {
        printf("%u , ", current->info.mid);
        current = current->next;
        count++;
    }
    if (count > 0) {
        printf("\b\b \n");
    }
    printf("DONE\n");
    return 0;
}
int suggest_movies(int uid) { /*Sixth event. 'S'*/
    struct user* target_user = NULL; 
    struct user* current_user = user_list_head;
    while (current_user != NULL) {         /* While loop for finding our user*/
        if (current_user->uid == uid) {
            target_user = current_user;
            break;  /*If found break*/
        }
        current_user = current_user->next;
    }
    if (target_user == NULL) {
        return -1; /*If the user is not found return -1 */
    }
    current_user = user_list_head;
    int tmp = 1; /* temp var for adding to head or tail */
    while (current_user != NULL) {
        if (current_user->uid != uid && current_user->watchHistory != NULL) {
            struct movie* movie_to_suggest = current_user->watchHistory; /*Pop movie from current users watch history stack*/
            current_user->watchHistory = movie_to_suggest->next;
            struct suggested_movie* new_suggestion = (struct suggested_movie*)malloc(sizeof(struct suggested_movie));
            if (new_suggestion == NULL) {
                return -1; /*If malloc fails return -1*/
            }
            new_suggestion->info = movie_to_suggest->info; /*Set movie info */
            if (tmp) { /* Add to the head */
                new_suggestion->next = target_user->suggestedHead;
                new_suggestion->prev = NULL;
                if (target_user->suggestedHead != NULL) {
                    target_user->suggestedHead->prev = new_suggestion;
                }
                target_user->suggestedHead = new_suggestion;
                if (target_user->suggestedTail == NULL) { 
                    target_user->suggestedTail = new_suggestion;
                }
            } else { /*Add to tail */
                new_suggestion->next = NULL;
                new_suggestion->prev = target_user->suggestedTail;
                if (target_user->suggestedTail != NULL) {
                    target_user->suggestedTail->next = new_suggestion;
                }
                target_user->suggestedTail = new_suggestion;
                if (target_user->suggestedHead == NULL) { 
                    target_user->suggestedHead = new_suggestion;
                }
            }
            if (tmp == 0) {
                tmp = 1;
            } else {   /*Simple yet effective way to control where the new movie will be added to (head or tail)*/
                tmp = 0;
            }
        }
        current_user = current_user->next;
    }
    printf("S %d\n", uid);   /*Print the suggested movies for the target user according to the given format*/
    printf(" User %d Suggested Movies = ", uid);
    struct suggested_movie* suggestion = target_user->suggestedHead;
    while (suggestion != NULL) {
        printf("%u , ", suggestion->info.mid);
        suggestion = suggestion->next;
    }
    printf("\b\b \nDONE\n");
    return 0; 
}
int filtered_movie_search(int uid, movieCategory_t category1, movieCategory_t category2, unsigned year) { /*Seventh event. 'F'*/
    struct user* target_user = user_list_head;
    while (target_user != NULL && target_user->uid != uid) { /*If the target user is not found return -1 */
        target_user = target_user->next;
    }
    if (target_user == NULL) {
        return -1;
    }
    add_movies_from_category(category_table[category1], target_user,year); /*Add movies according to the 2 given categories to the suggested list*/
    add_movies_from_category(category_table[category2], target_user,year);
    printf("F %d %s %s %u\n", uid, movieCategoryToString(category1), movieCategoryToString(category2), year); /*Print the users new suggested movies*/
    printf(" User %d Suggested Movies = ", uid);
    struct suggested_movie* suggestion = target_user->suggestedHead;
    while (suggestion != NULL) {
        printf("%u, ", suggestion->info.mid);
        suggestion = suggestion->next;
    }
    printf("\b\b \nDONE\n");
    return 0;
}
void take_off_movie(unsigned mid) { /*Eigth event. 'T'*/
    int user_count = 0; /*Var for number of users that had the movie in their suggested list */
    printf("T %u\n", mid);
    int i;
    struct user* current_user = user_list_head;
    while (current_user != NULL) { /*Iterate the user list*/
        struct suggested_movie *current = current_user->suggestedHead, *prev = NULL;
        while (current != NULL) { 
            if (current->info.mid == mid) { /*Check if this is the movie that needs to be removed and increase the user count*/
                printf(" %u removed from %d suggested list.\n", mid, current_user->uid);
                user_count++;
                if (prev != NULL) { /*Remove the movie from the suggested list*/
                    prev->next = current->next;
                } else {
                    current_user->suggestedHead = current->next;
                }
                if (current->next != NULL) {
                    current->next->prev = prev;
                } else {
                    current_user->suggestedTail = prev;
                }
                struct suggested_movie* to_delete = current;
                current = current->next;
            } else {
                prev = current;
                current = current->next;
            }
        }
        current_user = current_user->next;
    }
    char* category_name = "Unknown";  /* Find the category of the movie and */
    int new_category_size = 0;
    for (i = 0; i < CATEGORY_COUNT; i++) {
        struct movie **current = &category_table[i], *prev = NULL;
        while (*current != NULL) {
            if ((*current)->info.mid == mid) { /*Check if the current movie is the one to be removed*/
                category_name = movieCategoryToString(i); /*Find the category*/
                struct movie* to_delete = *current; 
                *current = (*current)->next; /*Remove the movie*/
            } else {
                if (*current) new_category_size++;
                prev = *current;
                current = &(*current)->next;
            }
        }
    }
    printf(" %u removed from %s category list.\n", mid, category_name); /*Print the new info about the removed movie according to the given format*/
    printf("Category list: %s  ", category_name);
    struct movie* current_movie = category_table[mid];
    while (current_movie != NULL) {
        printf("%u, ", current_movie->info.mid);
        current_movie = current_movie->next;
    }
    printf("\b\b \nDONE\n");
}
void print_movies(void) { /*Nineth event. 'M'*/
    char* category_names[CATEGORY_COUNT] = {
        "Horror", "Sci-fi", "Drama", "Romance", "Documentary", "Comedy"
    };
    printf("M\nCategorized Movies:\n");  /* Print the categorized movies*/
    int i;
    for (i = 0; i < CATEGORY_COUNT; i++) {
        printf(" %s: ", category_names[i]); /*Name of the category*/
        struct movie* current_movie = category_table[i];
        int movie_count = 0;
        while (current_movie != NULL) {
            printf("(%u),%d, ", current_movie->info.mid, ++movie_count); /*Print the mid and its position in the category list*/
            current_movie = current_movie->next; /*Onto the next movie in the category*/
        }
        if (movie_count > 0) {
            printf("\b\b \n");
        } else {
            printf("\n");
        }
    }
    printf("DONE\n");
}
void print_users(void) { /*Tenth and last event. 'P'*/
    struct user* current_user = user_list_head;
    printf("P\nUsers:\n");
    while (current_user != NULL) { /*Iterate through the user list*/
        printf(" %d:\n", current_user->uid);
        printf(" Suggested: "); /*Print the suggested movies of the user*/
        struct suggested_movie* current_suggested = current_user->suggestedHead;
        while (current_suggested != NULL) {/*Print each mid in the suggested lsit*/
            printf("%u , ", current_suggested->info.mid);
            current_suggested = current_suggested->next;
        }
        if (current_user->suggestedHead != NULL) {
            printf("\b\b \n");
        } else {
            printf("\n");
        }
        printf(" Watch History: "); /*Print the watch history of the user*/
        struct movie* current_history = current_user->watchHistory;
        while (current_history != NULL) { /*Print each mid in the watch history*/
            printf("%u , ", current_history->info.mid);
            current_history = current_history->next;
        }
        if (current_user->watchHistory != NULL) {
            printf("\b\b \n");
        } else {
            printf("\n");
        }
        current_user = current_user->next; 
    }
    printf("DONE\n");
}