#ifndef QUEUE_H
#define QUEUE_H

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>

// Queue node structure
typedef struct QueueNode {
    void *data;               // Pointer to the data stored in the node (generic type)
    size_t data_size;         // Size of the data stored in the node
    struct QueueNode *next;   // Pointer to the next node in the queue
} QueueNode;

// Queue structure
typedef struct {
    QueueNode *front;         // Pointer to the front node of the queue
    QueueNode *rear;          // Pointer to the rear node of the queue
    size_t size;              // Number of elements currently in the queue
} Queue;

// Creates and initializes a new queue
Queue *queue_create();

// Adds a new element to the rear of the queue
bool queue_enqueue(Queue *q, const void *data, size_t data_size);

// Removes an element from the front of the queue
bool queue_dequeue(Queue *q, void *data_out, size_t data_size);

// Retrieves the element at the front of the queue without removing it
bool queue_peek(Queue *q, void *data_out, size_t data_size);

int queue_is_empty(Queue* queue);

// Frees all memory associated with the queue
void queue_destroy(Queue *q);

#endif // QUEUE_H