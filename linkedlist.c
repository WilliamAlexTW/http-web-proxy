// This file was created on 05/04/2025 by William Alexander Tang Wai.
// This is an implementation of a doubly linked list, modified from
// COMP10002 Foundations of Algorithms 2023 Semester 2.

#include <stdio.h>
#include <stdlib.h>
#include <assert.h>

#include <string.h>
#include <strings.h>
#include <unistd.h>

#include "core.h"

// Make an empty list
list_t
*make_empty_list(void) {
	list_t *list;
	list = (list_t*)malloc(sizeof(*list));
	assert(list!=NULL);
	list->head = list->foot = NULL;
	list->current_size = 0;
	// The capacity is CACHE_NUM_ENTRIES by default.
	list->capacity = CACHE_NUM_ENTRIES;
	return list;
}

// Check if list is full.
int
is_full_list(list_t *list) {
	assert(list!=NULL);
	return list->current_size == CACHE_NUM_ENTRIES;
}

// Free the list.
void
free_list(list_t *list) {
	node_t *curr, *prev;
	
    if (list == NULL) {
        return;
    }

	curr = list->head;
	while (curr) {
		prev = curr;
		curr = curr->next;
		free(prev->request);
		free(prev->response);
		free(prev);
	}
	free(list);
}

// Insert at the head of the list.
list_t
*insert_at_head(list_t *list, data_t request, data_t response, int request_size, int response_size) {
	node_t *new;
	new = (node_t*)malloc(sizeof(*new));
	assert(list!=NULL && new!=NULL);
	new->request = (data_t)malloc(sizeof(char) * request_size);
	new->response = (data_t)malloc(sizeof(char) * response_size);
	memcpy(new->request, request, request_size);
	memcpy(new->response, response, response_size);
	new->request_size = request_size;
	new->response_size = response_size;
	new->cached_time = time(NULL);

	new->prev = NULL;
    new->next = list->head;
	if (list->foot==NULL) {
		/* this is the first insertion into the list */
		list->head = list->foot = new;
	} else {
		list->head->prev = new;
		list->head = new;
	}
    list->current_size++;
	return list;
}

// Get the foot of the list.
node_t
*get_foot(list_t *list) {
	assert(list!=NULL && list->foot!=NULL);
	return list->foot;
}

list_t
*move_node_to_head(list_t *list, node_t *node) {
	int request_size = node->request_size;
	int response_size = node->response_size;
	char request[request_size];
	char response[response_size];
	memcpy(request, node->request, request_size);
	memcpy(response, node->response, response_size);

	list = delete_node(list, node);
	node = NULL;
	list = insert_at_head(list, request, response, request_size, response_size);
	return list;
}

// Delete a node anywhere in the list.
list_t
*delete_node(list_t *list, node_t *node) {
    assert(list!=NULL && node!=NULL);

    node_t *prev_node = node->prev;
    node_t *next_node = node->next;

    if (prev_node == NULL && next_node == NULL) {
        // Only one node in the list.
        list->head = NULL;
        list->foot = NULL;
    } else if (prev_node == NULL) {
        // Head of list.
        list->head = next_node;
        next_node->prev = prev_node;
    } else if (next_node == NULL) {
        // Tail of list.
        list->foot = prev_node;
        prev_node->next = next_node;
    } else {
        // Middle of list.
        prev_node->next = next_node;
        next_node->prev = prev_node;
    }

	free(node->request);
	free(node->response);
    free(node);
	node = NULL;

    list->current_size--;
    return list;
}

// Find a node in the list.
node_t
*find_node(list_t *list, data_t request, int request_size) {
	node_t *curr;
	assert(list!=NULL);
	curr = list->head;
	while (curr) {
		if (curr->request_size == request_size) {
			if (memcmp(curr->request, request, request_size) == 0) {
				return curr;
			}
		}
		curr = curr->next;
	}
    return NULL;
}