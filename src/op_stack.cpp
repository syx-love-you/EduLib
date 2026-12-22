/* 034254328 刘思栋*/

#include "op_stack.h"

#include <new>

void OpStackInit(OpStack* stack) {
  stack->data = nullptr;
  stack->size = 0;
  stack->capacity = 0;
}

void OpStackDestroy(OpStack* stack) {
  delete[] stack->data;
  stack->data = nullptr;
  stack->size = 0;
  stack->capacity = 0;
}

bool OpStackIsEmpty(const OpStack* stack) { return stack->size == 0; }

size_t OpStackSize(const OpStack* stack) { return stack->size; }

static bool OpStackReserve(OpStack* stack, size_t capacity) {
  if (capacity <= stack->capacity) {
    return true;
  }
  size_t newCapacity = stack->capacity == 0 ? 8 : stack->capacity;
  while (newCapacity < capacity) {
    newCapacity *= 2;
  }
  OperationRecord* newData =
      new (std::nothrow) OperationRecord[newCapacity];
  if (!newData) {
    return false;
  }
  for (size_t i = 0; i < stack->size; ++i) {
    newData[i] = stack->data[i];
  }
  delete[] stack->data;
  stack->data = newData;
  stack->capacity = newCapacity;
  return true;
}

bool OpStackPush(OpStack* stack, const OperationRecord& record) {
  if (stack->size == stack->capacity &&
      !OpStackReserve(stack, stack->size + 1)) {
    return false;
  }
  stack->data[stack->size++] = record;
  return true;
}

bool OpStackPop(OpStack* stack, OperationRecord* out) {
  if (stack->size == 0) {
    return false;
  }
  --stack->size;
  if (out) {
    *out = stack->data[stack->size];
  }
  return true;
}

const OperationRecord* OpStackTop(const OpStack* stack) {
  if (stack->size == 0) {
    return nullptr;
  }
  return &stack->data[stack->size - 1];
}
