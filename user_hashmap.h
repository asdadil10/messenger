// user_hashmap.h - OWNER: Abdullah. Separate chaining, username ->
// UserProfile*. The map owns the profiles it stores.
#pragma once
#include "user_profile.h"
#include <string>

class UserHashMap {
  struct Node {
    std::string key;
    UserProfile *value;
    Node *next;
  };
  Node **buckets;
  int capacity;
  int count;

  size_t hashOf(const std::string &s) const {
    size_t h = 5381;
    for (unsigned char c : s)
      h = h * 33 + c;
    return h % (size_t)capacity;
  }

public:
  explicit UserHashMap(int cap = 101) : capacity(cap), count(0) {
    buckets = new Node *[capacity];
    for (int i = 0; i < capacity; i++)
      buckets[i] = nullptr;
  }
  ~UserHashMap() {
    for (int i = 0; i < capacity; i++)
      for (Node *n = buckets[i]; n;) {
        Node *nx = n->next;
        delete n->value;
        delete n;
        n = nx;
      }
    delete[] buckets;
  }
  UserHashMap(const UserHashMap &) = delete;
  UserHashMap &operator=(const UserHashMap &) = delete;

  bool insert(const std::string &key, UserProfile *v) {
    if (lookup(key))
      return false;
    size_t i = hashOf(key);
    buckets[i] = new Node{key, v, buckets[i]}; // push at head of chain
    count++; // TODO: rehash when count > 2*capacity
    return true;
  }
  UserProfile *lookup(const std::string &key) const {
    for (Node *n = buckets[hashOf(key)]; n; n = n->next)
      if (n->key == key)
        return n->value;
    return nullptr;
  }
  bool remove(const std::string &key) {
    size_t i = hashOf(key);
    Node *prev = nullptr;
    for (Node *n = buckets[i]; n; prev = n, n = n->next)
      if (n->key == key) {
        if (prev)
          prev->next = n->next;
        else
          buckets[i] = n->next;
        delete n->value;
        delete n;
        count--;
        return true;
      }
    return false;
  }
  int size() const { return count; }

  template <class F> void forEach(F f) const { // used by save()
    for (int i = 0; i < capacity; i++)
      for (Node *n = buckets[i]; n; n = n->next)
        f(n->value);
  }
};
