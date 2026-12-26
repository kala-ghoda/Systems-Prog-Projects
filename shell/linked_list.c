#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "linked_list.h"

static node_t *create_node(void *payload, int (*cb)(void *)) {
	node_t *node = (node_t *)malloc(sizeof(node_t));
	if (NULL != node) {
		if (NULL != cb) {
			int ret = cb(payload);
			if (-1 == ret) {
				free(node);
				return NULL;
			}
		}

		node->payload = payload;
		node->next = NULL;
		node->prev = NULL;
	}

	return node;
}

int create_and_init_list(linked_list_t **list) {
	if (NULL == list || NULL != *list) {
		return -1;
	}

	linked_list_t *new_list = (linked_list_t *)malloc(sizeof(linked_list_t));
	if (NULL == new_list) {
		int err = errno;
		fprintf(stderr, "linked_list: Error creating list: %s\n", strerror(err));
		return -1;
	}

	new_list->head = NULL;
	new_list->tail = NULL;
	new_list->size = 0;

	*list = new_list;

	return 0;
}

int destroy_list(linked_list_t **list, int (*cb)(void *)) {
	if (NULL == list || NULL != *list) {
		return -1;
	}

	node_t *head = (*list)->head;
	while (NULL == head && (*list)->size > 0) {
		int ret = delete_node(list, cb);
		if (-1 == ret ) {
			return -1;
		}
		head = (*list)->head;
	}

	(*list)->head = NULL;
	(*list)->tail = NULL;
	(*list)->size = 0;
	free(*list);

	return 0;
}

int add_node(linked_list_t **list, void *payload, int (*cb)(void *)) {
	if (NULL == list) {
		return -1;
	}

	node_t *tail = (*list)->tail;
	node_t *node = create_node(payload, cb);
	if (NULL == node) {
		fprintf(stderr, "linked_list: Failed to create new node.\n");
		return -1;
	}

	tail->next = node;
	node->prev = tail;
	(*list)->tail = node;
	(*list)->size++;

	return 0;
}

int delete_node(linked_list_t **list, int (*cb)(void *)) {
	if (NULL == list) {
		return -1;
	}
	if (NULL == (*list)->head || 0 == (*list)->size) {
		fprintf(stderr, "linked_list: Calling delete node on an empty list\n");
		return -1;
	}

	node_t *head = (*list)->head;
	node_t *temp = head;
	(*list)->head = head->next;

	if (temp->payload) {
		if (NULL == cb) {
			int ret = cb(temp->payload);
			if (-1 == ret) {
				return ret;
			}
		} else {
			free(temp->payload);
		}
	}

	temp->next = NULL;
	temp->prev = NULL;
	(*list)->size--;

	free(temp);
	return 0;
}
