/*****************************************************
 * @file   Movie.c                                   *
 * @author Paterakis Giorgos <geopat@csd.uoc.gr>     *
 *                                                   *
 * @brief Implementation for Movie.h 				 *
 * Project: Winter 2023						         *
 *****************************************************/
#include "Movie.h"
int next_Prime(int max_users, int primes_g[], int primes_g_size) { /*Find the next number from the prime table. This will be used for setting the hash table size.*/
    for (int i = 0; i < primes_g_size; i++) {
        if (primes_g[i] >= max_users) {
            return primes_g[i];
        }
    }
    return -1;  /*Prime not found return -1 */
}
int hash_Function(int userID, int hashtable_size) {
    return userID % hashtable_size;
}
void init_Hash_Table(int max_users, int primes_g[], int primes_g_size) { /*Assisting function that is called inside the main so the hash table is initialized coorectly*/
    hashtable_size = next_Prime(max_users, primes_g, primes_g_size);
    user_hashtable_p = malloc(sizeof(user_t*) * hashtable_size);
    if (user_hashtable_p == NULL) {
        printf("Malloc failed for hashtable.\n");
    }
    for (int i = 0; i < hashtable_size; i++) {
        user_hashtable_p[i] = NULL;
    }
}
void delete_user_history(userMovie_t *history) { /*Assisting function that deletes a user's history*/
    if (history == NULL) {
        return;
    }
    delete_user_history(history->lc);
    delete_user_history(history->rc);
}
void init_CategoryArray() { /*Assisting function that sets null for the categoryArray*/
    for (int i = 0; i < 6; i++) {
        categoryArray[i] = malloc(sizeof(movieCategory_t));
        if (categoryArray[i] == NULL) {
            printf("Failed to allocate memory for category %d.\n", i);
            continue;
        }
        categoryArray[i]->movie = NULL; /*Init the movie to null */
    }
}
new_movie_t* insert_new_movie(new_movie_t *root, int movieID, int category, int year) { /*Assisting function for the A event*/
    if (root == NULL) { /*Create new node if tree is empty*/
        new_movie_t *new_node = (new_movie_t *)malloc(sizeof(new_movie_t));
        if (new_node == NULL) {
            return NULL; /*Malloc failed*/
        }
        new_node->movieID = movieID;
        new_node->category = category;
        new_node->year = year;
        new_node->watchedCounter = 0;
        new_node->sumScore = 0;
        new_node->lc = new_node->rc = NULL;
        return new_node;
    }
    if (movieID < root->movieID) { /*If it aint empty put the new node in the correct position in the tree*/
        root->lc = insert_new_movie(root->lc, movieID, category, year);
    } else if (movieID > root->movieID) {
        root->rc = insert_new_movie(root->rc, movieID, category, year);
    }
    return root;
}
void print_in_order(new_movie_t *root) { /*Assisting function for printing a tree in order*/
    if (root == NULL) {
        return;
    }
    print_in_order(root->lc);
    printf("\n%d,", root->movieID);
    print_in_order(root->rc);
}
movie_t* put_into_category(movie_t *root, int movieID, int year, int watchedCounter, int sumScore) { /*Assisting function that puts a movie inside the category tree*/
    if (root == NULL) {
        movie_t *new_node = (movie_t *)malloc(sizeof(movie_t));
        if (new_node == NULL) {
            return NULL; /*Malloc failed */
        }
        new_node->movieID = movieID;
        new_node->year = year;
        new_node->watchedCounter = watchedCounter;
        new_node->sumScore = sumScore;
        new_node->lc = new_node->rc = NULL;
        return new_node;
    }
    if (movieID < root->movieID) {
        root->lc = put_into_category(root->lc, movieID, year, watchedCounter, sumScore);
    } else if (movieID > root->movieID) {
        root->rc = put_into_category(root->rc, movieID, year, watchedCounter, sumScore);
    }
    return root;
}
void print_categorytree_in_order(movie_t *root) { /*Assisting function that prints the category tree in order*/
    if (root == NULL) {
        return;
    }
    print_categorytree_in_order(root->lc);
    printf("%d, ", root->movieID);
    print_categorytree_in_order(root->rc);
}
void transfer(new_movie_t **node, movie_t **categoryRoot) { /*Assisting function that transfers a movie from the new releases tree to the category tree*/
    if (*node == NULL) return;
    *categoryRoot = put_into_category(*categoryRoot, (*node)->movieID, (*node)->year, (*node)->watchedCounter, (*node)->sumScore);
}
void delete_transfer(new_movie_t **root) { /*Assisting function that deletes the left and right subtrees and then after it transfers the movie it deletes the node*/
    if (*root == NULL)
        return;
    delete_transfer(&((*root)->lc));
    delete_transfer(&((*root)->rc));
    int categoryIndex = (*root)->category;
    if (categoryArray[categoryIndex] != NULL) {
        transfer(root, &(categoryArray[categoryIndex]->movie));
    }
}
void insert_lo(userMovie_t **root, userMovie_t *newUserMovie) { /*Assisting function that inserts nodes in the leaf oriented (lo) watch history of the user*/
    if (*root == NULL) {
        *root = newUserMovie;
        (*root)->parent = NULL;
        (*root)->lc = NULL;
        (*root)->rc = NULL;
    } else {
        userMovie_t *tmp = *root;
        userMovie_t *parent = NULL;
        while (tmp != NULL && (tmp->lc != NULL || tmp->rc != NULL)) {  /*Find the right leaf and replace with new internal node */
            parent = tmp;
            if (newUserMovie->movieID < tmp->movieID) {
                tmp = tmp->lc;
            } else {
                tmp = tmp->rc;
            }
        }
        userMovie_t *internal = (userMovie_t *)malloc(sizeof(userMovie_t));
        if (!internal) {
            printf("Malloc failed for internal node\n");
        }
        if (newUserMovie->movieID < tmp->movieID) { /*Compare the 2 keys and assign children accordingly*/
            internal->lc = newUserMovie;
            internal->rc = tmp;
            internal->lc->parent = internal;
            internal->rc->parent = internal;
            internal->movieID = tmp->movieID; /*Key of the internal node = key of the rc*/
        } else {
            internal->lc = tmp;
            internal->rc = newUserMovie;
            internal->lc->parent = internal;
            internal->rc->parent = internal;
            internal->movieID = newUserMovie->movieID;
        }
        if (parent == NULL) {
            *root = internal; /*Tree has only the root so its leaf is the root */
        } else if (parent->lc == tmp) { /*New internal node = old leaf*/
            parent->lc = internal;
        } else {
            parent->rc = internal;
        }
    }
}
void print_user_history_in_order(userMovie_t *root) { /*Assisting function that prints the users history in order*/
    if (root == NULL) return;
    print_user_history_in_order(root->lc);
    if (root->lc == NULL && root->rc == NULL) {   /*Print only when the node is a leaf*/
        printf("%d, %d\n", root->movieID, root->score);
    }
    print_user_history_in_order(root->rc);
}
/**
 * @brief Creates a new user.
 * Creates a new user with userID as its identification.
 *
 * @param userID The new user's identification
 *
 * @return 1 on success
 *         0 on failure
 */
int register_user(int userID){/*First event R.*/
    int count = 0;
    if (userID > max_id) {
        printf("User id %d is bigger than max id %d\n", userID, max_id);
        return 0;
    }
    if (count >= max_users) {
        printf("Error: Maximum number of users (%d) exceeded\n", max_users);
        return 0;
    }
    int index = hash_Function(userID, hashtable_size);
    user_t *current = user_hashtable_p[index];
    while (current != NULL) {
        if (current->userID == userID) { /*checking if user already exists*/
            return 0;
        }
        current = current->next;
    }
    user_t *new_user = (user_t *) malloc(sizeof(user_t));
    if (new_user == NULL) { /*Memory alloc failed*/
        return 0;
    }
    new_user->userID = userID; /*init the user*/
    new_user->history = NULL;
    new_user->next = user_hashtable_p[index];
    user_hashtable_p[index] = new_user; /*Put the user at the start of the chain*/
    count++;
    printf("R %d\n", userID); /*Print the information based on the given format*/
    printf("Chain %d of Users:\n", index);
    current = user_hashtable_p[index];
    while (current != NULL) {
        printf("%d\n", current->userID);
        if (current->next == NULL) {
            break; /*Make sure we dont go past the last user*/
        }
        current = current->next;
    }
    printf("DONE\n");
    return 1;
}
/**
 * @brief Deletes a user.
 * Deletes a user with userID from the system, along with users' history tree.
 *
 * @param userID The new user's identification
 *
 * @return 1 on success
 *         0 on failure
 */
int unregister_user(int userID) { /*Second event U.*/
    int index = hash_Function(userID, hashtable_size);
    user_t *current = user_hashtable_p[index];
    user_t *prev = NULL;
    while (current != NULL) {  /*Search for the user inside the chain*/
        if (current->userID == userID) {
            delete_user_history(current->history); /*Delete the users history that is going to be unregistered*/
            if (prev == NULL) {
                user_hashtable_p[index] = current->next;   /*Remove him from the chain*/
            } else {
                prev->next = current->next;
            }
            printf("U %d\n", userID);  /*Print the information based on the given format*/
            printf("Chain %d of Users:\n", index);
            current = user_hashtable_p[index];
            while (current != NULL) {
                printf("%d\n", current->userID);
                current = current->next;
            }
            printf("DONE\n");
            return 1;
        }
        prev = current;
        current = current->next;
    }
    return 0; /*Failed to find the user*/
}
    /**
    * @brief Add new movie to new release binary tree.
    * Create a node movie and insert it in 'new release' binary tree.
    *
    * @param movieID The new movie identifier
    * @param category The category of the movie
    * @param year The year movie released
    *
    * @return 1 on success
    *         0 on failure
    */
int add_new_movie(int movieID, int category, int year) { /*Third event A.*/
    new_releases = insert_new_movie(new_releases, movieID, category, year);
    if (new_releases == NULL) {
        return 0; /*If it fails to add a new movie it returns 0*/
    }
    printf("A %d %d %d\n", movieID, category, year);
    printf("New releases Tree:\n");
    print_in_order(new_releases); /*print the new tree of the new releases in order*/
    printf("\nDONE\n");
    return 1;
}
    /**
    * @brief Distribute the movies from new release binary tree to the array of categories.
    *
    * @return 0 on success
    *         1 on failure
    */
int distribute_movies(void) { /*Fourth event D.*/
    if (new_releases == NULL) {
        printf("No new releases to distribute.\n");
        return 0;
    }
    delete_transfer(&new_releases);
    printf("D\n");
    printf("Movie Category Array:\n");
    for (int i = 0; i < 6; i++) {
        printf("category %d:", i);
        if (categoryArray[i] != NULL && categoryArray[i]->movie != NULL) {
            print_categorytree_in_order(categoryArray[i]->movie);
        }
        printf("\n");
    }
    printf("DONE\n");
    return 1;
}
    /**
    * @brief User rates the movie with identification movieID with score
    *
    * @param userID The identifier of the user
    * @param category The Category of the movie
    * @param movieID The identifier of the movie
    * @param score The score that user rates the movie with id movieID
    *
    * @return 1 on success
    *         0 on failure
    */
int watch_movie(int userID, int category, int movieID, int score) {
        if (category < 0 || category >= 6 || categoryArray[category] == NULL) {
            printf("Invalid category\n");
            return 0;
        }
        movie_t *currentMovie = categoryArray[category]->movie; /*Search for the movie inside the category */
        while (currentMovie != NULL) {
            if (currentMovie->movieID == movieID) {
                currentMovie->watchedCounter += 1;
                currentMovie->sumScore += score;
                break;
            } else if (movieID < currentMovie->movieID) {
                currentMovie = currentMovie->lc;
            } else {
                currentMovie = currentMovie->rc;
            }
        }
        if (currentMovie == NULL) {
            printf("MovieID %d not found in category %d\n", movieID, category);
            return 0;
        }
        int index = hash_Function(userID, hashtable_size);
        user_t *currentUser = user_hashtable_p[index];
        while (currentUser != NULL && currentUser->userID != userID) { /*Search for the user inside the chain and update the history*/
            currentUser = currentUser->next;
        }
        if (currentUser == NULL) {
            printf("UserID %d not found\n", userID);
            return 0;
        }
        userMovie_t *newUserMovie = (userMovie_t *)malloc(sizeof(userMovie_t));
        if (newUserMovie == NULL) {
            printf("Malloc failed for new user movie\n");
            return 0;
        }
        newUserMovie->movieID = movieID;
        newUserMovie->category = category;
        newUserMovie->score = score;
        newUserMovie->lc = newUserMovie->rc = NULL;
        insert_lo(&(currentUser->history), newUserMovie);
        printf("W %d %d %d %d\n", userID, category, movieID, score);
        printf("History Tree of user %d:\n", userID);
        print_user_history_in_order(currentUser->history);
        printf("DONE\n");
        return 1;
}
/**
 * @brief Identify the best rating score movie and cluster all the movies of a category.
 *
 * @param userID The identifier of the user
 * @param score The minimum score of a movie
 *
 * @return 1 on success
 *         0 on failure
 */
int filter_movies(int userID, int score) {
    return 1;
}
/**
 * @brief Find movies from categories withn median_score >= score t
 *
 * @param userID The identifier of the user
 * @param category Array with the categories to search.
 * @param score The minimum score the movies we want to have
 *
 * @return 1 on success
 *         0 on failure
 */
int user_stats(int userID) {
     return 1;
}
/**
 * @brief Search for a movie with identification movieID in a specific category.
 *
 * @param movieID The identifier of the movie
 * @param category The category of the movie
 *
 * @return 1 on success
 *         0 on failure
 */
int search_movie(int movieID, int category) { /*Eighth event I.*/
    if (category < 0 || category >= 6 || categoryArray[category] == NULL) {
        printf("Invalid category\n");
        return 0;
    }
    movie_t *current = categoryArray[category]->movie;
    while (current != NULL) {   /*Searching for the movie inside the given category */
        if (current->movieID == movieID) {
            printf("I %d %d %d\nDONE\n", movieID, category, current->year);
            return 1;
        } else if (movieID < current->movieID) {
            current = current->lc;
        } else {
            current = current->rc;
        }
    }
    printf("Movie with ID %d not found in category %d\n", movieID, category);
    return 0;
}
    /**
    * @brief Prints the movies in movies categories array.
    * @return 1 on success
    *         0 on failure
    */
int print_movies(void) { /*Nineth event M.*/
    printf("Movie Category Array:\n");
    for (int i = 0; i < 6; i++) {
        printf("category%d :\n", i);
        if (categoryArray[i] != NULL && categoryArray[i]->movie != NULL) {
            print_categorytree_in_order(categoryArray[i]->movie);
        } else {
            printf(" No movies in category %d\n", i);
        }
    }
    printf("DONE\n");
    return 1;
}
    /**
   * @brief Prints the users hashtable.
   * @return 1 on success
   *         0 on failure
   */
int print_users(void) { /*Tenth event P.*/
    if (hashtable_size == 0) {
        printf("No users in the hashtable\n");
        return 0;
    }
    for (int i = 0; i < hashtable_size; i++) {
        printf("Chain %d of Users: \n", i);
        user_t *current = user_hashtable_p[i];
        if (current == NULL) {
            printf("No users in chain %d \n", i);
            continue;
        }
        while (current != NULL) {
            printf("%d \n", current->userID);
            printf("History Tree: \n");
            print_user_history_in_order(current->history);
            current = current->next;
        }
        printf("\n");
    }
    printf("DONE\n");
    return 1;
}