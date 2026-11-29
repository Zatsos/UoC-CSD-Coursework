/*****************************************************
 * @file   Movie.c                                   *
 * @author Paterakis Giorgos <geopat@csd.uoc.gr>     *
 *                                                   *
 * @brief Implementation for Movie.h 				 *
 * Project: Winter 2023						         *
 *****************************************************/
#include "Movie.h"
int nextPrime(int max_users, int primes_g[], int primes_g_size) { /*Find the next number from the prime table. This will be used for setting the hash table size.*/
    for (int i = 0; i < primes_g_size; i++) {
        if (primes_g[i] >= max_users) {
            return primes_g[i];
        }
    }
    return -1;  /*Prime not found return -1 */
}
int hashFunction(int userID, int hashtable_size) {
    return userID % hashtable_size;
}
void initHashTable(int max_users, int primes_g[], int primes_g_size) { /*Init hash table*/
    hashtable_size = nextPrime(max_users, primes_g, primes_g_size);
    user_hashtable_p = malloc(sizeof(user_t*) * hashtable_size);
    for (int i = 0; i < hashtable_size; i++) {
        user_hashtable_p[i] = NULL;
    }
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
 int register_user(int userID){ /*First event R, Register User.*/
    int index = hashFunction(userID, hashtable_size);
    user_t *new_user = (user_t *)malloc(sizeof(user_t));
    if (new_user == NULL) {/*Memory alloc failed*/
        return 0; /
    }
    new_user->userID = userID; /*init the user*/
    new_user->history = NULL;
    new_user->next = user_hashtable_p[index];
    user_hashtable_p[index] = new_user; /*Put the user at the start of the cahin*/
    printf("R %d\n", userID);  /*Print the info based on the given format*/
    printf("Chain %d of Users:\n", index);
    user_t *current = user_hashtable_p[index];
    while (current != NULL) {
        printf("%d\n", current->userID);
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
 int unregister_user(int userID){ /*Second event U, Unregister User.*/
	 int index = hashFunction(userID, hashtable_size);
         user_t *current = user_hashtable_p[index];
         user_t *prev = NULL;
         while (current != NULL) {
             if (current->userID == userID) {
                 if (prev == NULL) {
                     user_hashtable_p[index] = current->next;
                 } else {
                     prev->next = current->next;
                 }
                 return 1; /*Success*/
             }
             prev = current;
             current = current->next;
         }
         return 0; /*User was npt found.*/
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

 int add_new_movie(int movieID, int category, int year){
	 return 1;
 }
 
 /**
 * @brief Distribute the movies from new release binary tree to the array of categories.
 *
 * @return 0 on success
 *         1 on failure
 */

 int distribute_movies(void){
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

 int watch_movie(int userID,int category, int movieID, int score){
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

 int filter_movies(int userID, int score){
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

 int user_stats(int userID){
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

 int search_movie(int movieID, int category){
	 return 1;
 }
 
 /**
 * @brief Prints the movies in movies categories array.
 * @return 1 on success
 *         0 on failure
 */

 int print_movies(void){
	 return 1;
 }
 
  /**
 * @brief Prints the users hashtable.
 * @return 1 on success
 *         0 on failure
 */

 int print_users(void){
	 return 1;
 }
 
