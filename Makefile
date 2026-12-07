messenger: main.cpp engine.h message.h user_profile.h user_hashmap.h contact_trie.h chat_dll.h dispatch_heap.h
	g++ -std=c++17 -Wall -Wextra -o messenger main.cpp
clean:
	rm -f messenger users.db messages.db inboxes.db heaps.db
