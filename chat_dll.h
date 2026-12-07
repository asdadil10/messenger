// chat_dll.h - OWNER: Jalees. One doubly linked list per conversation.
// The list owns its MessageNodes (heap and inboxes only hold pointers).
#pragma once
#include "message.h"

class ChatHistoryDLL {
  MessageNode *head;
  MessageNode *tail;
  int count;

public:
  ChatHistoryDLL() : head(nullptr), tail(nullptr), count(0) {}
  ~ChatHistoryDLL() {
    while (head) {
      MessageNode *n = head->next;
      delete head;
      head = n;
    }
  }
  ChatHistoryDLL(const ChatHistoryDLL &) = delete;
  ChatHistoryDLL &operator=(const ChatHistoryDLL &) = delete;

  void appendMessage(MessageNode *m) { // O(1)
    m->prev = tail;
    m->next = nullptr;
    // check if something exists before m
    if (tail)
      tail->next = m;
    else // else if the list is empty then make the m head
      head = m;
    tail = m;
    count++;
  }

  MessageNode *findById(int id) const { // newest first
    for (MessageNode *n = tail; n; n = n->prev)
      if (n->msg_id == id)
        return n;
    return nullptr;
  }

  bool softDelete(int id) {
    MessageNode *m = findById(id);
    if (!m)
      return false;
    m->is_deleted = true;
    return true;
  }

  // Fills out[0..k-1] oldest to newest with the last n messages. Returns k.
  int getRecent(int n, MessageNode **out) const {
    int k = (n < count) ? n : count;
    MessageNode *cur = tail;
    for (int i = k - 1; i >= 0; i--) {
      out[i] = cur;
      cur = cur->prev;
    }
    return k;
  }

  int size() const { return count; }

  template <class F>
  void forEach(F f) const { // oldest to newest, used by save()
    for (MessageNode *n = head; n; n = n->next)
      f(n);
  }
};
