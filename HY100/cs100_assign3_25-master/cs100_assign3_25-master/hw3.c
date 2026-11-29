/* hw3.c */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MOVIES_FILE "movies.dat"

typedef struct Movie {
    char *title;
    int year;
    float income;
    struct Movie *next;
} Movie;


Movie *load_movies(const char *filename) {/* diabasma tainiwn apto .dat arxeio */
    FILE *fp = fopen(filename, "rb");
    if (!fp) {
        return NULL;
    }

    Movie *head = NULL;
    Movie *tail = NULL;

    while (1) {
        int name_len;
        if (fread(&name_len, sizeof(int), 1, fp) != 1) { 
            break; /* EOF h sfalma */
        }

        char *title = (char *)malloc(name_len);
        if (!title) {
            fprintf(stderr, "Memory allocation error\n");
            break;
        }
        if (fread(title, sizeof(char), name_len, fp) != (size_t)name_len) {
            free(title);
            break;
        }

        int year;
        float income;
        if (fread(&year, sizeof(int), 1, fp) != 1 ||
            fread(&income, sizeof(float), 1, fp) != 1) {
            free(title);
            break;
        }

        Movie *node = (Movie *)malloc(sizeof(Movie));
        if (!node) {
            fprintf(stderr, "Memory allocation error\n");
            free(title);
            break;
        }
        node->title = title;
        node->year = year;
        node->income = income;
        node->next = NULL;

        if (!head) {
            head = tail = node;
        } else {
            tail->next = node;
            tail = node;
        }
    }

    fclose(fp);
    return head;
}


void save_movies(const char *filename, Movie *head) {/* kanei save th lista sto .dat arxeio  */
    FILE *fp = fopen(filename, "wb");
    if (!fp) {
        fprintf(stderr, "Cannot open file %s for writing\n", filename);
        return;
    }

    Movie *cur = head;
    while (cur) {
        int name_len = (int)(strlen(cur->title) + 1); /* to "+1"einai gia to \0  */
        fwrite(&name_len, sizeof(int), 1, fp);
        fwrite(cur->title, sizeof(char), name_len, fp);
        fwrite(&cur->year, sizeof(int), 1, fp);
        fwrite(&cur->income, sizeof(float), 1, fp);
        cur = cur->next;
    }

    fclose(fp);
}


void free_movies(Movie *head) {/* free listas gia apodesmeush mnhmhs */
    Movie *cur = head;
    while (cur) {
        Movie *next = cur->next;
        free(cur->title);
        free(cur);
        cur = next;
    }
}

/* euresh tainias me bash to titlo */
Movie *find_movie(Movie *head, const char *title) {
    Movie *cur = head;
    while (cur) {
        if (strcmp(cur->title, title) == 0) {
            return cur;
        }
        cur = cur->next;
    }
    return NULL;
}


Movie *insert_movie(Movie *head, const char *title, int year, float income) {/* pros8hkh tainias sto telos ths listas */
    Movie *node = (Movie *)malloc(sizeof(Movie));
    if (!node) {
        fprintf(stderr, "Memory allocation error\n");
        return head;
    }

    node->title = (char *)malloc(strlen(title) + 1);
    if (!node->title) {
        fprintf(stderr, "Memory allocation error\n");
        free(node);
        return head;
    }
    strcpy(node->title, title);
    node->year = year;
    node->income = income;
    node->next = NULL;

    if (!head) {
        return node;
    }

    Movie *cur = head;
    while (cur->next) {
        cur = cur->next;
    }
    cur->next = node;
    return head;
}


Movie *delete_movie(Movie *head, const char *title) {/* diagrafh tainias meta thn 1h emfanish titlou */
    Movie *cur = head;
    Movie *prev = NULL;

    while (cur) {
        if (strcmp(cur->title, title) == 0) {
            if (prev) {
                prev->next = cur->next;
            } else {
                head = cur->next;
            }
            free(cur->title);
            free(cur);
            return head;
        }
        prev = cur;
        cur = cur->next;
    }
    return head;
}


void add_income(Movie *head, const char *title, float income_add) {/* aukshsh tzirou */
    Movie *m = find_movie(head, title);
    if (m) {
        m->income += income_add;
    }
}


void list_all(Movie *head) {/* tupwsh olwn twn tainiwn */
    Movie *cur = head;
    while (cur) {
        printf("%s %d %.2f\n", cur->title, cur->year, cur->income);
        cur = cur->next;
    }
}

void list_after(Movie *head, int year) { /*tupwsh twn gurismenwn tainiwn meta thn tade xronia*/
    Movie *cur = head;
    while (cur) {
        if (cur->year > year) {
            printf("%s %d %.2f\n", cur->title, cur->year, cur->income);
        }
        cur = cur->next;
    }
}


Movie *sort_movies(Movie *head) {/* taksinomhsh listas alfabitika me bash to onoma*/
    if (!head || !head->next) {
        return head;
    }
    Movie *sorted = NULL;

    while (head) {
        Movie *node = head;
        head = head->next;
        node->next = NULL;

        if (!sorted || strcmp(node->title, sorted->title) < 0) {
            node->next = sorted;
            sorted = node;
        } else {
            Movie *cur = sorted;
            while (cur->next && strcmp(cur->next->title, node->title) < 0) {
                cur = cur->next;
            }
            node->next = cur->next;
            cur->next = node;
        }
    }

    return sorted;
}

void print_usage(const char *progname) {
    fprintf(stderr,
            "Usage:\n"
            "  %s --reset\n"
            "  %s --insert <movie> <year> <income>\n"
            "  %s --delete <movie>\n"
            "  %s --list-all\n"
            "  %s --list-after <year>\n"
            "  %s --add <movie> <income>\n"
            "  %s --sort\n",
            progname, progname, progname, progname, progname, progname, progname);
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        print_usage(argv[0]);
        return 1;
    }
    Movie *head = load_movies(MOVIES_FILE);

    
    if (strcmp(argv[1], "--reset") == 0) {/* epilogh entolhs */
        if (argc != 2) {
            print_usage(argv[0]);
            free_movies(head);
            return 1;
        }
        free_movies(head);
        head = NULL;

    } else if (strcmp(argv[1], "--insert") == 0) {
        if (argc != 5) {
            print_usage(argv[0]);
            free_movies(head);
            return 1;
        }
        const char *title = argv[2];
        int year = atoi(argv[3]);
        float income = (float)atof(argv[4]);

        head = insert_movie(head, title, year, income);

    } else if (strcmp(argv[1], "--delete") == 0) {
        if (argc != 3) {
            print_usage(argv[0]);
            free_movies(head);
            return 1;
        }
        const char *title = argv[2];
        head = delete_movie(head, title);

    } else if (strcmp(argv[1], "--list-all") == 0) {
        if (argc != 2) {
            print_usage(argv[0]);
            free_movies(head);
            return 1;
        }
        list_all(head);

    } else if (strcmp(argv[1], "--list-after") == 0) {
        if (argc != 3) {
            print_usage(argv[0]);
            free_movies(head);
            return 1;
        }
        int year = atoi(argv[2]);
        list_after(head, year);

    } else if (strcmp(argv[1], "--add") == 0) {
        if (argc != 4) {
            print_usage(argv[0]);
            free_movies(head);
            return 1;
        }
        const char *title = argv[2];
        float income_add = (float)atof(argv[3]);
        add_income(head, title, income_add);

    } else if (strcmp(argv[1], "--sort") == 0) {
        if (argc != 2) {
            print_usage(argv[0]);
            free_movies(head);
            return 1;
        }
        head = sort_movies(head);

    } else {
        print_usage(argv[0]);
        free_movies(head);
        return 1;
    }

    /* save sto movies.dat */
    save_movies(MOVIES_FILE, head);
    free_movies(head);

    return 0;
}
