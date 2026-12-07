// user_profile.h - one account. Owned by UserHashMap.
#pragma once
#include "message.h"
#include <string>

// The inbox is its own little list so it doesn't touch MessageNode::prev/next
// (those belong to the conversation's doubly linked list).
struct InboxEntry {
  MessageNode *msg; // not owned, the DLL owns the node
  InboxEntry *next;
};

struct UserProfile {
  int user_id;
  std::string username, password_hash;
  bool is_online;
  InboxEntry *inbox_head;
  InboxEntry *inbox_tail;
  int unread;

  UserProfile(int id, const std::string &name, const std::string &hash)
      : user_id(id), username(name), password_hash(hash), is_online(false),
        inbox_head(nullptr), inbox_tail(nullptr), unread(0) {}

  ~UserProfile() { clearInbox(); }

  void addToInbox(MessageNode *m) { // append at tail = keeps dispatch order
    InboxEntry *e = new InboxEntry{m, nullptr};
    if (inbox_tail != nullptr)
      inbox_tail->next = e;
    else
      inbox_head = e;
    inbox_tail = e;
    unread++;
  }
  void clearInbox() {
    while (inbox_head != nullptr) {
      InboxEntry *n = inbox_head->next;
      delete inbox_head;
      inbox_head = n;
    }
    inbox_tail = nullptr;
    unread = 0;
  }
};
