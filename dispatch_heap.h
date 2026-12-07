// dispatch_heap.h - OWNER: Jalees. Binary max-heap of pending messages.
// Higher priority first; on a tie the lower msg_id (older message) wins.
#pragma once
#include "message.h"
#include <string>
#include <utility>

class DispatchHeap {
  MessageNode **a;
  int sz, cap;

  static bool higher(const MessageNode *x, const MessageNode *y) {
    if (x->priority != y->priority)
      return x->priority > y->priority;
    return x->msg_id < y->msg_id;
  }

  void grow() {
    int newcap = cap * 2;
    MessageNode **b = new MessageNode *[newcap];
    for (int i = 0; i < sz; i++)
      b[i] = a[i];
    delete[] a;
    a = b;
    cap = newcap;
  }

  void siftUp(int i) {
    while (i > 0) {
      // for 0 as parent [(1-1)/2 = 0], [(2-1)/2 = 0.5 ~= 0]
      int p = (i - 1) / 2;
      // if the parent has high pirority break here.
      if (!higher(a[i], a[p]))
        break;
      // else swap and move up to the parent to continue
      std::swap(a[i], a[p]);
      i = p;
    }
  }

  void siftDown(int i) {
    for (;;) {
      int l = 2 * i + 1, r = l + 1, best = i;
      if (l < sz && higher(a[l], a[best]))
        best = l;
      if (r < sz && higher(a[r], a[best]))
        best = r;
      if (best == i)
        break;
      std::swap(a[i], a[best]);
      i = best;
    }
  }
public:
  DispatchHeap() : sz(0), cap(16) { a = new MessageNode *[cap]; }
  ~DispatchHeap() { delete[] a; } // does not own the nodes

  DispatchHeap(const DispatchHeap &) = delete;
  DispatchHeap &operator=(const DispatchHeap &) = delete;

  void push(MessageNode *m) { // O(log n)
    if (sz == cap)
      grow();
    a[sz] = m;
    siftUp(sz++);
  }

  MessageNode *popMax() { // O(log n)
    if (sz == 0)
      return nullptr;
    MessageNode *top = a[0];
    // [root = size - 1] and at the same time [size = size - 1]
    a[0] = a[--sz];
    // if the current tree is not empty then shrink the array
    if (sz)
      siftDown(0);
    return top;
  }
  // Comma-separated msg_ids in heap order, used by MessagingEngine::save().
  std::string csv() const {
    std::string s;
    for (int i = 0; i < sz; i++) {
      if (i)
        s.push_back(',');
      s.append(std::to_string(a[i]->msg_id));
    }
    return s;
  }

  bool isEmpty() const { return sz == 0; }
  int size() const { return sz; }
};
