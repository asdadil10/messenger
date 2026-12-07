// main.cpp - OWNER: Adil. The command loop: read a line, pick a command, call
// the engine.
#include "engine.h"
#include <cctype>
#include <iostream>
#include <string>

static std::string toLower(std::string s) {
  for (char &c : s)
    c = (char)std::tolower((unsigned char)c);
  return s;
}

// Everything left on the line after the arguments already read, minus leading
// spaces.
static std::string restOfLine(std::istringstream &in) {
  std::string rest;
  std::getline(in, rest);
  size_t i = rest.find_first_not_of(' ');
  return (i == std::string::npos) ? "" : rest.substr(i);
}

static void printHelp() {
  std::cout << "Commands:\n"
               "  /register <user> <pass>    /login <user> <pass>    /logout\n"
               "  /search <prefix>           /msg <user> <text>      /urgent "
               "<user> <text>\n"
               "  /dispatch                  /inbox                  /history "
               "<user> <n>\n"
               "  /delete <user> <msg_id>    /whoami                 /help     "
               " /quit\n";
}

int main() {
  MessagingEngine engine; // loads users.db, messages.db, inboxes.db, heaps.db
  std::cout << "Messenger ready. Type /help for commands.\n";

  std::string line;
  while (true) {
    std::cout << "> ";
    if (!std::getline(std::cin, line))
      break; // Ctrl+D also exits

    std::istringstream in(line);
    std::string cmd;
    in >> cmd;
    if (cmd.empty())
      continue;

    if (cmd == "/quit")
      break;
    else if (cmd == "/help")
      printHelp();
    else if (cmd == "/whoami")
      engine.whoami();
    else if (cmd == "/logout")
      engine.logout();
    else if (cmd == "/dispatch")
      engine.dispatch();
    else if (cmd == "/inbox")
      engine.inbox();
    else if (cmd == "/register" || cmd == "/login") {
      std::string user, pass;
      in >> user >> pass;
      if (user.empty() || pass.empty()) {
        std::cout << "Usage: " << cmd << " <user> <pass>\n";
        continue;
      }
      if (cmd == "/register")
        engine.registerUser(toLower(user), pass);
      else
        engine.login(toLower(user), pass);
    } else if (cmd == "/search") {
      std::string prefix;
      in >> prefix;
      if (prefix.empty())
        std::cout << "Usage: /search <prefix>\n";
      else
        engine.search(toLower(prefix));
    } else if (cmd == "/msg" || cmd == "/urgent") {
      std::string to;
      in >> to;
      std::string text = restOfLine(in);
      if (to.empty() || text.empty()) {
        std::cout << "Usage: " << cmd << " <user> <text>\n";
        continue;
      }
      engine.send(toLower(to), text, cmd == "/urgent" ? 2 : 0);
    } else if (cmd == "/history") {
      std::string peer;
      int n = 0;
      in >> peer >> n;
      if (peer.empty() || n <= 0)
        std::cout << "Usage: /history <user> <n>\n";
      else
        engine.history(toLower(peer), n);
    } else if (cmd == "/delete") {
      std::string peer;
      int id = 0;
      in >> peer >> id;
      if (peer.empty() || id <= 0)
        std::cout << "Usage: /delete <user> <msg_id>\n";
      else
        engine.remove(toLower(peer), id);
    } else
      std::cout << "Unknown command. Type /help.\n";
  }

  engine.save();
  std::cout << "Saved. Bye.\n";
  return 0;
}
