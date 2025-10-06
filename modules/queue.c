#include "../includes/queue.h"

// Create a new queue
Queue *queue_create() {
    Queue *q = malloc(sizeof(Queue));
    if (!q) return NULL;
    q->front = q->rear = NULL;
    q->size = 0;
    return q;
}


// Enqueue a struct (pushes to rear)
bool queue_enqueue(Queue *q, const void *data, size_t data_size) {
    QueueNode *new_node = malloc(sizeof(QueueNode));
    if (!new_node) return false;

    new_node->data = malloc(data_size);
    if (!new_node->data) {
        free(new_node);
        return false;
    }

    // Copy the struct data
    memcpy(new_node->data, data, data_size);
    new_node->data_size = data_size;
    new_node->next = NULL;

    if (queue_is_empty(q)) {
        q->front = q->rear = new_node;
    } else {
        q->rear->next = new_node;
        q->rear = new_node;
    }
    q->size++;
    return true;
}

// Dequeue a struct (pops from front)
bool queue_dequeue(Queue *q, void *data_out, size_t data_size) {
    if (queue_is_empty(q)) return false;

    QueueNode *temp = q->front;
    
    // Copy data to output
    if (data_out) {
        memcpy(data_out, temp->data, temp->data_size < data_size ? 
              temp->data_size : data_size);
    }

    if (q->front == q->rear) {
        q->front = q->rear = NULL;
    } else {
        q->front = q->front->next;
    }

    free(temp->data);
    free(temp);
    q->size--;
    return true;
}

// Peek at front struct without removing
bool queue_peek(Queue *q, void *data_out, size_t data_size) {
    if (queue_is_empty(q)) return false;
    
    memcpy(data_out, q->front->data, 
          q->front->data_size < data_size ? q->front->data_size : data_size);
    return true;
}

int queue_is_empty(Queue* queue) {
    return queue->front == NULL;
}

// Free the queue and all its nodes
void queue_destroy(Queue *q) {
    while (!queue_is_empty(q)) {
        queue_dequeue(q, NULL, 0);
    }
    free(q);
}