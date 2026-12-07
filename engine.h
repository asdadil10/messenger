// engine.h - OWNER: Adil. Glue between the command loop and the four
// structures. Methods print their own results so main.cpp stays thin.
#pragma once
#include <ctime>
#include <fstream>
#include <functional>
#include <iostream>
#include <sstream>
#include <string>
#include <unordered_map>

#include "chat_dll.h"
#include "contact_trie.h"
#include "dispatch_heap.h"
#include "message.h"
#include "user_hashmap.h"
#include "user_profile.h"

// One shared chat list per pair of users. Names are stored in sorted order.
struct Conversation {
  std::string a, b;
  ChatHistoryDLL chat;
  Conversation *next;
  Conversation(const std::string &x, const std::string &y, Conversation *n)
      : a(x), b(y), chat(), next(n) {}
};

class MessagingEngine {
  UserHashMap users;
  ContactTrie trie;
  DispatchHeap heap;
  Conversation *conversations = nullptr;
  UserProfile *current = nullptr;
  int next_user_id = 1;
  int next_msg_id = 1;

  // ---------- helpers ----------
  static std::string
  hashPassword(const std::string &pass) { // fine for demonstration purposes
    return std::to_string(std::hash<std::string>{}(pass));
  }
  static std::string now() {
    return std::to_string((long long)std::time(nullptr));
  }

  bool needLogin() const {
    if (!current) {
      std::cout << "Log in first: /login <user> <pass>\n";
      return true;
    }
    return false;
  }

  Conversation *findConversation(const std::string &x, const std::string &y,
                                 bool create) {
    const std::string &a = (x < y) ? x : y;
    const std::string &b = (x < y) ? y : x;
    for (Conversation *c = conversations; c; c = c->next)
      if (c->a == a && c->b == b)
        return c;
    if (!create)
      return nullptr;
    conversations = new Conversation(a, b, conversations);
    return conversations;
  }

  void printMessage(const MessageNode *m) const {
    std::cout << "  [" << m->msg_id << "] ";
    if (m->priority == 2 && !m->is_deleted)
      std::cout << "[URGENT] ";
    std::cout << m->sender << ": "
              << (m->is_deleted ? "This message was deleted" : m->content)
              << "\n";
  }

  static bool splitField(std::istringstream &in, std::string &out) {
    return (bool)std::getline(in, out, '|');
  }

public:
  MessagingEngine() { load(); }
  ~MessagingEngine() {
    while (conversations) {
      Conversation *n = conversations->next;
      delete conversations;
      conversations = n;
    }
  }

  MessagingEngine(const MessagingEngine &) = delete;
  MessagingEngine &operator=(const MessagingEngine &) = delete;

  // ---------- accounts ----------
  void registerUser(const std::string &name, const std::string &pass) {
    if (users.lookup(name)) {
      std::cout << "That username is taken.\n";
      return;
    }
    UserProfile *u = new UserProfile(next_user_id++, name, hashPassword(pass));
    users.insert(name, u); // hash map owns the profile
    trie.insert(name);     // trie only stores the name
    std::cout << "Registered " << name << ".\n";
  }

  void login(const std::string &name, const std::string &pass) {
    UserProfile *u = users.lookup(name);
    if (!u || u->password_hash != hashPassword(pass)) {
      std::cout << "Wrong username or password.\n";
      return;
    }
    if (current)
      current->is_online = false;
    current = u;
    u->is_online = true;
    std::cout << "Logged in as " << name << ". " << u->unread
              << " unread message(s).\n";
  }

  void logout() {
    if (needLogin())
      return;
    current->is_online = false;
    std::cout << "Logged out " << current->username << ".\n";
    current = nullptr;
  }

  void whoami() const {
    if (current)
      std::cout << "You are " << current->username << ".\n";
    else
      std::cout << "Nobody is logged in.\n";
  }

  // ---------- search ----------
  void search(const std::string &prefix) {
    std::string out[20];
    int k = trie.autocomplete(prefix, out, 20);
    if (k == 0) {
      std::cout << "No matches.\n";
      return;
    }
    std::cout << "Matches:";
    for (int i = 0; i < k; i++)
      std::cout << " " << out[i];
    std::cout << "\n";
  }

  // ---------- messaging ----------
  void send(const std::string &to, const std::string &text, int priority) {
    if (needLogin())
      return;
    if (!users.lookup(to)) {
      std::cout << "No such user: " << to << "\n";
      return;
    }
    MessageNode *m = new MessageNode(next_msg_id++, current->username, to, text,
                                     priority, now());
    findConversation(current->username, to, true)
        ->chat.appendMessage(m); // history (DLL owns m)
    heap.push(m);                // waits for /dispatch
    std::cout << "Queued message " << m->msg_id << " (priority " << priority
              << "). Run /dispatch to deliver.\n";
  }

  void dispatch() {
    if (heap.isEmpty()) {
      std::cout << "Nothing to dispatch.\n";
      return;
    }
    while (!heap.isEmpty()) {
      MessageNode *m = heap.popMax();
      UserProfile *r = users.lookup(m->receiver);
      if (!r)
        continue;
      r->addToInbox(m);
      std::cout << "Delivered " << m->msg_id << " (priority " << m->priority
                << ") to " << m->receiver << "\n";
    }
  }

  void inbox() {
    if (needLogin())
      return;
    if (!current->inbox_head) {
      std::cout << "Inbox is empty.\n";
      return;
    }
    for (InboxEntry *e = current->inbox_head; e; e = e->next)
      printMessage(e->msg);
    current->clearInbox();
  }

  void history(const std::string &peer, int n) {
    if (needLogin())
      return;
    Conversation *c = findConversation(current->username, peer, false);
    if (!c || n <= 0) {
      std::cout << "No history with " << peer << ".\n";
      return;
    }
    MessageNode **buf = new MessageNode *[n];
    int k = c->chat.getRecent(n, buf);
    for (int i = 0; i < k; i++)
      printMessage(buf[i]);
    delete[] buf;
  }

  void remove(const std::string &peer, int msg_id) {
    if (needLogin())
      return;
    Conversation *c = findConversation(current->username, peer, false);
    MessageNode *m = c ? c->chat.findById(msg_id) : nullptr;
    if (!m) {
      std::cout << "Message not found.\n";
      return;
    }
    if (m->sender != current->username) {
      std::cout << "You can only delete your own messages.\n";
      return;
    }
    c->chat.softDelete(msg_id);
    std::cout << "Message " << msg_id << " deleted.\n";
  }

  // ---------- disk ----------
  // users.db:    id|username|hash
  // messages.db: id|sender|receiver|priority|deleted|timestamp|text
  // inboxes.db:  username|msg_id,msg_id,...
  // heaps.db:    count\nmsg_id,msg_id,...
  void save() {
    std::ofstream u("users.db");
    users.forEach([&](UserProfile *p) {
      u << p->user_id << '|' << p->username << '|' << p->password_hash << '\n';
    });

    std::ofstream m("messages.db");
    for (Conversation *c = conversations; c; c = c->next)
      c->chat.forEach([&](MessageNode *n) {
        m << n->msg_id << '|' << n->sender << '|' << n->receiver << '|'
          << n->priority << '|' << (n->is_deleted ? 1 : 0) << '|'
          << n->timestamp << '|' << n->content << '\n';
      });

    // Inboxes only hold pointers into the conversations written above, so the
    // message ids are enough. Walk with a temporary cursor: save() must leave
    // the live inbox list untouched.
    std::ofstream i("inboxes.db");
    users.forEach([&](UserProfile *p) {
      if (!p->inbox_head)
        return;
      i << p->username << '|';
      for (InboxEntry *e = p->inbox_head; e; e = e->next) {
        i << e->msg->msg_id;
        if (e->next)
          i << ',';
      }
      i << '\n';
    });

    // Same for the heap: save the pending ids, then rebuild it on load.
    std::ofstream h("heaps.db");
    h << heap.size() << '\n' << heap.csv() << '\n';
  }

  void load() {
    // msg_id -> node, used to re-link inboxes and the heap after the
    // conversations have been loaded (the DLLs own the nodes).
    std::unordered_map<int, MessageNode *> byId;
    std::string line;

    std::ifstream u("users.db");
    while (std::getline(u, line)) {
      std::istringstream in(line);
      std::string id, name, hash;
      if (!splitField(in, id) || !splitField(in, name) ||
          !std::getline(in, hash))
        continue;
      UserProfile *p = new UserProfile(std::stoi(id), name, hash);
      users.insert(name, p);
      trie.insert(name);
      if (p->user_id >= next_user_id)
        next_user_id = p->user_id + 1;
    }

    std::ifstream f("messages.db");
    while (std::getline(f, line)) {
      std::istringstream in(line);
      std::string id, s, r, pr, del, ts, text;
      if (!splitField(in, id) || !splitField(in, s) || !splitField(in, r) ||
          !splitField(in, pr) || !splitField(in, del) || !splitField(in, ts) ||
          !std::getline(in, text))
        continue;
      MessageNode *m =
          new MessageNode(std::stoi(id), s, r, text, std::stoi(pr), ts);
      m->is_deleted = (del == "1");
      findConversation(s, r, true)->chat.appendMessage(m);
      byId[m->msg_id] = m;
      if (m->msg_id >= next_msg_id)
        next_msg_id = m->msg_id + 1;
    }

    std::ifstream i("inboxes.db");
    while (std::getline(i, line)) {
      std::istringstream in(line);
      std::string key, id;
      if (!splitField(in, key))
        continue;
      UserProfile *u = users.lookup(key);
      if (!u)
        continue;
      while (std::getline(in, id, ',')) {
        if (id.empty())
          continue;
        auto it = byId.find(std::stoi(id));
        if (it != byId.end())
          u->addToInbox(it->second);
      }
    }

    std::ifstream h("heaps.db");
    if (std::getline(h, line)) { // first line is the count, not needed
      if (std::getline(h, line)) {
        std::istringstream in(line);
        std::string id;
        while (std::getline(in, id, ',')) {
          if (id.empty())
            continue;
          auto it = byId.find(std::stoi(id));
          if (it != byId.end())
            heap.push(it->second); // push() restores the heap property
        }
      }
    }
  }
};
