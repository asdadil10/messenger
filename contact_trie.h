// contact_trie.h - OWNER: Adil. Prefix tree over usernames (ASCII).
#pragma once
#include <string>

class ContactTrie {
  // Custom Node struct for use as a node in the Trie
  // The overall veiw would be as
  // adil, adil2, ali, adam
  //      a---d--i--L*--2*
  //      |   |
  //      l   a--m*
  //      |
  //      i*
  struct Node {
    // next 128 nodes (most empty in small data)
    Node *next[128];
    // if this marks the end of a path (one complete name or so)
    bool is_end;

    Node() : is_end(false) {
      // init all the sub nodeptr as null
      for (int i = 0; i < 128; i++) {
        next[i] = nullptr;
      }
    }

    ~Node() {
      // cleanup of all the dynamically allocated memory
      for (int i = 0; i < 128; i++)
        delete next[i];
    }
  };

  Node *root;

  // DFS under a node, appending every complete word to out[] (alphabetical).
  void collect(Node *n, std::string &cur, std::string *out, int &found,
               int max) const {

    // if found required amount of keywords
    if (found >= max)
      return;

    // if this is the end of a keyword add to out[] and increment found
    if (n->is_end) {
      // out[found++] = curr
      out[found] = cur;
      found++;
    }

    // loop over all the possible combinations
    for (int c = 0; c < 128; c++)
      // if next character exists
      if (n->next[c] != nullptr) {
        // because we are storing next characters mapped to ASCII codes
        cur.push_back((char)c);

        // resursively call the collect fn to find next matches
        collect(n->next[c], cur, out, found, max);

        // pop to get back to the initial state for next branches from the same
        // parent or grandparents and so on.
        cur.pop_back();
      }
  }

public:
  ContactTrie() : root(new Node()) {}
  ~ContactTrie() { delete root; }

  ContactTrie(const ContactTrie &) = delete;
  ContactTrie &operator=(const ContactTrie &) = delete;

  void insert(const std::string &word) { // O(L)
    Node *n = root;
    for (unsigned char c : word) {
      if (c >= 128)
        continue;
      if (n->next[c] == nullptr)
        n->next[c] = new Node();
      n = n->next[c];
    }
    n->is_end = true;
  }

  // Fills out[] with up to max matches, returns how many. O(L + K).
  int autocomplete(const std::string &prefix, std::string *out, int max) const {
    Node *n = root;
    // check if the path actually exists in the trie
    for (unsigned char c : prefix) {
      if (c >= 128 || !n->next[c])
        return 0;
      n = n->next[c];
    }
    // if it exists follow the path to the matches
    std::string cur = prefix;
    int found = 0;
    collect(n, cur, out, found, max);
    return found;
  }
};
