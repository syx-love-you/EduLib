/*034254329 张志远*/

#ifndef CIRCULAR_QUEUE_H_
#define CIRCULAR_QUEUE_H_

#include <cstddef>
#include "my_string.h"

const size_t kPickupQueueCapacity = 256;

struct PickupRequest {
  int requestId = 0;
  String studentNo;
  String isbn;
  int quantity = 0;
};

struct CircularQueue {
  PickupRequest* data = nullptr;
  size_t capacity = 0;
  size_t front = 0;
  size_t rear = 0;
  size_t size = 0;
};

void QueueInit(CircularQueue* queue,
               size_t capacity = kPickupQueueCapacity);
void QueueDestroy(CircularQueue* queue);
bool QueueIsEmpty(const CircularQueue* queue);
bool QueueIsFull(const CircularQueue* queue);
size_t QueueSize(const CircularQueue* queue);
bool QueueEnQueue(CircularQueue* queue, const PickupRequest& request);
bool QueueDeQueue(CircularQueue* queue, PickupRequest* out);
bool QueuePushFront(CircularQueue* queue, const PickupRequest& request);
const PickupRequest* QueueFront(const CircularQueue* queue);
bool QueueContainsIsbn(const CircularQueue* queue, const String& isbn);

#endif  // CIRCULAR_QUEUE_H_
