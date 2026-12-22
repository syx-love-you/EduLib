/* 034254327 刘思栋*/

#ifndef OP_STACK_H_
#define OP_STACK_H_

#include <cstddef>
#include "my_string.h"

#include "circular_queue.h"
#include "linked_list.h"

enum OpType {
  OP_SELECT_ADD = 0,
  OP_SELECT_CANCEL = 1,
  OP_PICKUP_SERVE = 2,
  OP_STOCK_CHANGE = 3,
};

struct OperationRecord {
  OpType type = OP_SELECT_ADD;
  int recordId = 0;
  String isbn;
  int quantity = 0;
  int oldStock = 0;
  SelectionRecord snapshot;
  PickupRequest request;
};

struct OpStack {
  OperationRecord* data = nullptr;
  size_t size = 0;
  size_t capacity = 0;
};

void OpStackInit(OpStack* stack);
void OpStackDestroy(OpStack* stack);
bool OpStackIsEmpty(const OpStack* stack);
size_t OpStackSize(const OpStack* stack);
bool OpStackPush(OpStack* stack, const OperationRecord& record);
bool OpStackPop(OpStack* stack, OperationRecord* out);
const OperationRecord* OpStackTop(const OpStack* stack);

#endif  // OP_STACK_H_
