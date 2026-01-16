// This file was created on 09/05/2025 by William Alexander Tang Wai.
// Some code from Project 1 was reused and modified.

// https://www.geeksforgeeks.org/lru-cache-implementation/

#ifndef CORE_H
#define CORE_H

#include <stdlib.h>
#include <time.h>

#define PORT_ARG                "-p"
#define CACHE_ARG               "-c"

#define PORT_80                 "80"
#define BACKLOG                 10

#define REQUEST_BUFFER_SIZE     8192
#define RESPONSE_BUFFER_SIZE    16384

#define CACHE_NUM_ENTRIES       10
#define CACHE_REQUEST_SIZE      2000
#define CACHE_RESPONSE_SIZE     102400

// This is an implementation of a doubly linked list, modified from
// COMP10002 Foundations of Algorithms 2023 Semester 2.

typedef char *data_t;     // we can change the type of data_t
typedef struct node node_t;

struct node {
    data_t request;
    data_t response;
    int request_size;
    int response_size;
    time_t cached_time;
    node_t *next;
    node_t *prev;
};

typedef struct {
    int capacity;
    int current_size;
    node_t *head;   // point to the front of the linked list
    node_t *foot;   // the back
} list_t;

list_t *make_empty_list(void);
int is_full_list(list_t *list);
void free_list(list_t *list);
list_t *insert_at_head(list_t *list, data_t request, data_t response, int request_size, int response_size);
node_t *get_foot(list_t *list);
list_t *move_node_to_head(list_t *list, node_t *node);
list_t *delete_node(list_t *list, node_t *node);
node_t *find_node(list_t *list, data_t request, int request_size);

char *parse_arguments(int argc, char **argv, int *stages_2to5);
int create_listening_socket(char *service);
int accept_connection(int sockfd);
void handle_error(int *client_sockfd, int *server_sockfd, char *perror_msg, char *fprintf_msg);
int read_request(int sockfd, char *buffer);
int extract_last_line(char *buffer, char *last_line);
int extract_target(char *buffer, char *target, char *target_str);
int connect_to_server(char *host);
int find_header_length(char *buffer);
int extract_content_length(char *buffer);
int extract_cache_control(char *response, int response_size);
int extract_max_age(char *response, int response_size);

#endif