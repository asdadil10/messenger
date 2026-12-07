// message.h - shared record. Included by chat_dll.h, dispatch_heap.h, user_profile.h
#pragma once
#include <string>

struct MessageNode {
    int msg_id;
    std::string sender, receiver, content, timestamp;
    int priority;          // 0 normal, 1 catch-up, 2 urgent
    bool is_deleted;       // soft delete: node stays in the list
    MessageNode* prev;     // links used by ChatHistoryDLL
    MessageNode* next;

    MessageNode(int id, const std::string& s, const std::string& r,
                const std::string& c, int p, const std::string& t)
        : msg_id(id), sender(s), receiver(r), content(c), timestamp(t),
          priority(p), is_deleted(false), prev(nullptr), next(nullptr) {}
};
