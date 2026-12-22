#include "circular_queue.h"

#include <new>

void QueueInit(CircularQueue* queue, size_t capacity) {
  queue->data = capacity > 0
                    ? new (std::nothrow) PickupRequest[capacity]
                    : nullptr;
  queue->capacity = queue->data ? capacity : 0;
  queue->front = 0;/*初始化*/
  queue->rear = 0;
  queue->size = 0;
}

void QueueDestroy(CircularQueue* queue) {
  delete[] queue->data;
  queue->data = nullptr;
  queue->capacity = 0;/*重置*/
  queue->front = 0;
  queue->rear = 0;
  queue->size = 0;
}

bool QueueIsEmpty(const CircularQueue* queue) { return queue->size == 0; }

bool QueueIsFull(const CircularQueue* queue) {
  return queue->capacity == 0 || queue->size == queue->capacity;
}

size_t QueueSize(const CircularQueue* queue) { return queue->size; }

bool QueueEnQueue(CircularQueue* queue, const PickupRequest& request) {
  if (QueueIsFull(queue)) {
    return false;/*入队*/
  }
  queue->data[queue->rear] = request;
  queue->rear = (queue->rear + 1) % queue->capacity;
  queue->size++;
  return true;
}

bool QueueDeQueue(CircularQueue* queue, PickupRequest* out) {
  if (QueueIsEmpty(queue)) {
    return false;/*判断是否为空，出队*/
  }
  if (out) {
    *out = queue->data[queue->front];
  }
  queue->front = (queue->front + 1) % queue->capacity;
  queue->size--;
  return true;
}

bool QueuePushFront(CircularQueue* queue, const PickupRequest& request) {
  if (QueueIsFull(queue)) {
    return false;/*判断是否为满*/
  }
  queue->front = (queue->front + queue->capacity - 1) % queue->capacity;/*插入请求，头指针循环前移*/
  queue->data[queue->front] = request;
  queue->size++;
  return true;
}

const PickupRequest* QueueFront(const CircularQueue* queue) {
  if (QueueIsEmpty(queue)) {
    return nullptr;
  }
  return &queue->data[queue->front];
}

bool QueueContainsIsbn(const CircularQueue* queue, const String& isbn) {
  if (!queue->data) {
    return false;/*判断头指针是否为空*/
  }
  for (size_t i = 0; i < queue->size; ++i) {
    size_t pos = (queue->front + i) % queue->capacity;
    if (queue->data[pos].isbn == isbn) {
      return true;/*遍历查找书*/
    }
  }
  return false;
}
