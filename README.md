# Sports Complex Helpdesk Chatbot (C++, console)

A chatbot for a fictional sports complex. It answers questions (prices, timings, rules, events) and handles bookings
(book, cancel, view my bookings). Bookings are saved in `data/bookings.csv` after every change, so they survive a restart.

## Build and run
    g++ -std=c++17 main.cpp -o sports_chatbot
    ./sports_chatbot            (Windows PowerShell: .\sports_chatbot.exe)
Run it from this folder (the one that contains `data`).

## Files
| File | What it contains |
|---|---|
| `main.cpp` | starts the program |
| `structures.h` | helper functions + our own data structures: LinkedList, HashTable, MaxHeap, WordTree, AVLTree, Graph |
| `booking.h` | date/time functions, `Ground`, `Booking` and `BookingManager` classes |
| `chatbot.h` | `Faq`, `KnowledgeBase` (finds answers) and `Chatbot` (chat loop, booking questions, cancel, view) |
| `data/faq.txt` | the FAQs: `Topic\|Keywords\|Question\|Answer` |
| `data/grounds.txt` | the grounds: `ID\|Name\|Sport\|OffPeakRate\|PeakRate\|Capacity` |
| `data/related.txt` | pairs of related topics (the edges of the graph) |

## Where each data structure is used
| Data structure | Used for |
|---|---|
| Linked list | the list of FAQ numbers stored under each word |
| Hash table | word -> FAQs that contain the word (fast lookup) |
| Max heap | picks the best 3 matching FAQs |
| Tree of letters (WordTree) | recognises command words (book, cancel...) and sport words |
| AVL tree | bookings sorted by date+time+ground; finds double bookings and free slots (range search) |
| Graph (BFS) | "Related topics" (topics connected to the answer's topic) |
| Stack (STL) | remembers the last sports mentioned, for follow-up questions |
| Queue (STL) | used by the graph's BFS |
| Recursion | the AVL tree and the WordTree destructor |

## How an answer is found (simple version)
1. Remove stop words (the, is, a...) and plural 's' from the question.
2. For every word, the hash table gives the FAQs that contain it. Each FAQ gets 1 point per matching word.
3. The heap gives the 3 best FAQs.
4. If the best FAQ matches at least 60% of the words, its answer is shown. Otherwise: "I don't have an answer".
5. Short questions like "and the rules?" use the remembered sport (stack).

## Try these
    how much is futsal?
    and the rules?
    book
    my bookings
    cancel
Type `stop` during booking to leave it. Type `exit` to quit.

## Notes
- Phone numbers are stored as text; if Excel drops the leading 0, format the column as Text.
- Close `bookings.csv` in Excel before running the bot (Excel locks the file).
