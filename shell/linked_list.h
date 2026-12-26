#ifndef LINKED_LIST_H
#define LINKED_LIST_H

/**
 * @brief Linked list node type.
 *
 * @desription A generic node type for linked list. A node
 * is alloted dynamically. The payload is a `void*` genreic
 * payload, which should point to a dynamically created object.
 */
typedef struct node_t {
	void *payload;
	struct node_t *next;
	struct node_t *prev;
} node_t;

/**
 * @brief Linked list type.
 *
 * @desription List type for linked list. The list holds
 * both it's head and it's tail, making deletion and addition
 * easier. This is a queue type list. All additions are to the
 * tail and all deletions happen from the head.
 */
typedef struct linked_list_t {
	node_t *head;
	node_t *tail;
	size_t size;
} linked_list_t;

/**
 * @brief Function to create and initialize an empty list.
 *
 * @param[out] list Hold the created list.
 *
 * @return 0 if success, -1 on error.
 */
int create_and_init_list(linked_list_t **list);

/**
 * @brief Function to destroy the linked list and all its
 * data and node.
 *
 * @param[in/out] list Linked list to destroy.
 * @param[in] cb Callback function to destroy the payload. Nullable.
 *
 * @note The callback function signature has to be of format:
 * `int function(void *)` and it needs to return -1 on failure,
 * and 0 on success.
 *
 * @return 0 if success, -1 on error.
 */
int destroy_list(linked_list_t **list, int (*cb)(void *));

/**
 * @brief Function to add a node to the linked list.
 *
 * @param[in/out] list Linked list to destroy.
 * @param[in] payload Node payload to carry. Nullable.
 * @param[in] cb Callback function to initialize the payload. Nullable.
 *
 * @return 0 if success, -1 on error.
 */
int add_node(linked_list_t **list, void *payload, int (*cb)(void *));

/**
 * @brief Function to delete a node from the linked list.
 *
 * @param[in/out] list Linked list to destroy.
 * @param[in] cb Callback function to initialize the payload. Nullable.
 *
 * @return 0 if success, -1 on error.
 */
int delete_node(linked_list_t **list, int (*cb)(void *));

#endif
