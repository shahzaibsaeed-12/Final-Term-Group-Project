#pragma once
#include "booking.h"

class Faq {
    string topic, keywords, question, answer;

public:
    Faq(string t, string k, string q, string a) {
        topic = t;
        keywords = k;
        question = q;
        answer = a;
    }
    string getTopic() { return topic; }
    string getKeywords() { return keywords; }
    string getQuestion() { return question; }
    string getAnswer() { return answer; }
};

class KnowledgeBase {
    vector<Faq> faqs;
    HashTable index;
    Graph topics;
    vector<string> stopWords;

public:
    KnowledgeBase() {
        stopWords = split("a an the is are am was were be do does did i me my we us our you your it its he she "
                          "they them there here this that these those what whats which who when where why how "
                          "can could would should will may to of in on at for from by with about as and or but "
                          "if so please tell give show want need like know get got let just also any some very "
                          "ok okay have has had s t", ' ');
    }

    vector<string> tokenize(string text) {
        vector<string> words;
        string current = "";
        for (char c : text) {
            if (isalnum((unsigned char)c)) {
                current += tolower((unsigned char)c);
            } else if (current != "") {
                words.push_back(current);
                current = "";
            }
        }
        if (current != "") words.push_back(current);
        return words;
    }

    string stem(string word) {
        int n = (int)word.size();
        if (n > 3 && word[n - 1] == 's' && word[n - 2] != 's') return word.substr(0, n - 1);
        return word;
    }

    vector<string> getKeywords(string text) {
        vector<string> result;
        for (string w : tokenize(text))
            if (!contains(stopWords, w)) result.push_back(stem(w));
        return result;
    }

    bool load(string folder) {
        vector<vector<string>> rows;
        if (!readTable(folder + "/faq.txt", '|', 4, rows)) return false;
        for (vector<string> p : rows) faqs.push_back(Faq(p[0], p[1], p[2], p[3]));

        for (int id = 0; id < (int)faqs.size(); id++) {
            vector<string> done;
            for (string w : getKeywords(faqs[id].getTopic() + " " + faqs[id].getKeywords() + " " + faqs[id].getQuestion())) {
                if (contains(done, w)) continue;
                done.push_back(w);
                index.add(w, id);
            }
        }

        for (Faq& f : faqs) topics.addNode(f.getTopic());
        if (readTable(folder + "/related.txt", '|', 2, rows))
            for (vector<string> p : rows) topics.addEdge(p[0], p[1]);
        return true;
    }

    Faq& getFaq(int id) { return faqs[id]; }

    vector<string> relatedTopics(string topic) { return topics.relatedTopics(topic, 4); }

    void search(vector<string> words, string sport, vector<int>& top, vector<int>& percent) {
        top.clear();
        percent.clear();
        int n = (int)faqs.size();
        vector<int> matched(n, 0);
        vector<string> asked;

        for (string w : words) {
            if (contains(asked, w)) continue;
            asked.push_back(w);
            LinkedList* list = index.find(w);
            if (list != nullptr)
                for (int k = 0; k < list->size(); k++) matched[list->get(k)]++;
        }
        if (asked.empty()) return;

        vector<double> score(n, 0.0);
        for (int i = 0; i < n; i++) score[i] = matched[i];
        LinkedList* sportList = nullptr;
        if (sport != "") sportList = index.find(sport);
        if (sportList != nullptr)
            for (int k = 0; k < sportList->size(); k++) score[sportList->get(k)] += 0.5;

        MaxHeap heap;
        for (int i = 0; i < n; i++)
            if (matched[i] > 0) heap.insert(score[i] - i * 0.0001, i);

        while (!heap.empty() && top.size() < 3) {
            int id = heap.extractMax();
            top.push_back(id);
            percent.push_back(matched[id] * 100 / (int)asked.size());
        }
    }
};

class Chatbot {
    enum Command { CMD_BOOK = 1, CMD_CANCEL, CMD_VIEW, CMD_HELP, CMD_EXIT, CMD_GREET, CMD_THANKS };

    KnowledgeBase kb;
    BookingManager bookings;
    WordTree commands, sports;
    vector<string> sportNames, questionWords, quitWords;
    stack<string> lastSports;
    bool finished, inputEnded;

    void say(string text) { cout << "\nBot: " << text << "\n\n"; }

    string readLine() {
        string line;
        cout << "You: ";
        if (!getline(cin, line)) {
            inputEnded = true;
            return "stop";
        }
        return trim(line);
    }

    string ask(string question) {
        say(question);
        string answer = readLine();
        if (contains(quitWords, toLower(answer))) return "stop";
        return answer;
    }

    string askYesNo(string question) {
        string problem = "";
        while (true) {
            string answer = toLower(ask(problem + question));
            if (answer == "stop") return "stop";
            if (answer == "yes" || answer == "y" || answer == "ok" || answer == "sure" || answer == "confirm") return "yes";
            if (answer == "no" || answer == "n") return "no";
            problem = "Please answer yes or no.\n";
        }
    }

    void addWords(WordTree& tree, string words, int value) {
        for (string w : split(words, ' ')) tree.insert(w, value);
    }

    string welcomeText() {
        return "Hello! I am the Sports Complex helpdesk bot. Ask me about prices, timings, rules or events, "
               "or type 'book' to reserve a slot. Type 'help' to see everything I can do.";
    }

    string helpText() {
        return "I can help with:\n"
               "  - questions about prices, timings, rules, equipment and events\n"
               "    (for example: how much is futsal in the evening?)\n"
               "  - 'book'          reserve a slot\n"
               "  - 'cancel'        cancel a booking\n"
               "  - 'my bookings'   see your bookings\n"
               "  - 'exit'          leave the chat";
    }

    string stoppedText() { return "Okay, I stopped that. You can ask me a question or type 'book' to start again."; }

    int sportIn(vector<string> words) {
        for (string w : words) {
            int sport = sports.find(w);
            if (sport >= 0) return sport;
        }
        return -1;
    }

    void rememberSport(int sport) {
        if (lastSports.empty() || lastSports.top() != sportNames[sport]) lastSports.push(sportNames[sport]);
    }

    bool isValidName(string name) {
        if (name.size() < 2 || name.size() > 40) return false;
        bool hasLetter = false;
        for (char c : name) {
            if (isalpha((unsigned char)c)) hasLetter = true;
            else if (c != ' ' && c != '.' && c != '-' && c != '\'') return false;
        }
        return hasLetter;
    }

    string bookingLine(Booking& b) {
        return "ID " + to_string(b.getId()) + " | " + b.getGroundName() + " | " + dateText(b.getDate()) + " | " +
               hourText(b.getHour()) + " - " + hourText(b.getHour() + 1) + " | " + to_string(b.getPlayers()) +
               " player(s) | " + money(b.getTotal()) + " | " + (b.isActive() ? "ACTIVE" : "CANCELLED");
    }

    void answerQuestion(string message, vector<string> tokens) {
        vector<string> words = kb.getKeywords(message);

        string sport = "";
        int sportNumber = sportIn(tokens);
        if (sportNumber >= 0) rememberSport(sportNumber);
        else if (words.size() <= 3 && !lastSports.empty()) sport = lastSports.top();

        vector<int> top, percent;
        kb.search(words, sport, top, percent);

        if (top.empty() || percent[0] < 60) {
            say("Sorry, I don't have an answer for that yet. Try asking about prices, opening hours, "
                "rules, equipment or tournaments, or type 'book' to reserve a slot.");
            return;
        }

        Faq& best = kb.getFaq(top[0]);
        int topicSport = sportIn(kb.tokenize(best.getTopic()));
        if (topicSport >= 0) rememberSport(topicSport);

        string reply = best.getAnswer();

        string others = "";
        for (int i = 1; i < (int)top.size(); i++)
            if (percent[i] == percent[0]) others += "\n  - " + kb.getFaq(top[i]).getQuestion();
        if (others != "") reply += "\n\nYou may also want to ask:" + others;

        vector<string> related = kb.relatedTopics(best.getTopic());
        for (int i = 0; i < (int)related.size(); i++) reply += (i == 0 ? "\n\nRelated topics: " : ", ") + related[i];
        say(reply);
    }

    bool askName(string& name) {
        string problem = "";
        while (true) {
            string answer = ask(problem + "What is your name?");
            if (answer == "stop") return false;
            if (isValidName(answer)) {
                name = answer;
                return true;
            }
            problem = "Please enter a valid name (letters only, 2 to 40 characters).\n";
        }
    }

    bool askPhone(string& phone) {
        string problem = "";
        while (true) {
            string answer = ask(problem + "What is your phone number? (10 to 13 digits)");
            if (answer == "stop") return false;
            string clean = bookings.cleanPhone(answer);
            if (clean != "") {
                phone = clean;
                return true;
            }
            problem = "That does not look like a phone number.\n";
        }
    }

    vector<int> findGrounds(string answer) {
        string text = toLower(answer);
        vector<int> found;
        for (Ground& g : bookings.getGrounds()) {
            bool sameNumber = (to_string(g.getId()) == text);
            bool nameHasText = (text.size() >= 3 && toLower(g.getName()).find(text) != string::npos);
            if (sameNumber || nameHasText) found.push_back(g.getId());
        }
        int sport = sportIn(kb.tokenize(text));
        if (found.empty() && sport >= 0)
            for (Ground& g : bookings.getGrounds())
                if (g.getSport() == sportNames[sport]) found.push_back(g.getId());
        return found;
    }

    bool askGround(int& groundId) {
        string menu = "Which ground or sport do you want? (type the number or the name)";
        for (Ground& g : bookings.getGrounds())
            menu += "\n  " + to_string(g.getId()) + ". " + g.getName() + " - " + money(g.getOffPeakRate()) + "/hour, " +
                    money(g.getPeakRate()) + "/hour from 5 PM (up to " + to_string(g.getCapacity()) + " players)";
        string problem = "";
        while (true) {
            string answer = ask(problem + menu);
            if (answer == "stop") return false;
            vector<int> found = findGrounds(answer);
            if (found.size() == 1) {
                groundId = found[0];
                return true;
            }
            if (found.empty()) {
                problem = "I could not find that ground.\n";
            } else {
                problem = "There is more than one option, please type the number:";
                for (int id : found) problem += "\n  " + to_string(id) + ". " + bookings.findGround(id)->getName();
                problem += "\n";
            }
        }
    }

    bool askDate(int groundId, int& date) {
        int lastDay = todayKey();
        for (int i = 0; i < MAX_DAYS_AHEAD; i++) lastDay = nextDay(lastDay);

        string problem = "";
        while (true) {
            string answer = ask(problem + "Which date? (today, tomorrow, or DD-MM-YYYY, up to " + to_string(MAX_DAYS_AHEAD) + " days ahead)");
            if (answer == "stop") return false;
            int key;
            if (!parseDate(answer, key)) problem = "I did not understand that date. Use today, tomorrow or DD-MM-YYYY.\n";
            else if (key < todayKey()) problem = "That date is in the past.\n";
            else if (key > lastDay) problem = "You can book only " + to_string(MAX_DAYS_AHEAD) + " days ahead.\n";
            else if (bookings.freeHours(groundId, key).empty()) problem = "That day is fully booked for this ground. Please pick another date.\n";
            else {
                date = key;
                return true;
            }
        }
    }

    bool askHour(int groundId, int date, int& hour) {
        vector<int> free = bookings.freeHours(groundId, date);
        string freeText = "";
        for (int i = 0; i < (int)free.size(); i++) freeText += (i > 0 ? ", " : "") + hourText(free[i]);

        string problem = "";
        while (true) {
            string answer = ask(problem + "Free slots on " + dateText(date) + ":\n  " + freeText +
                                "\nWhich start time do you want? (for example 6 pm)");
            if (answer == "stop") return false;
            int h;
            if (parseHour(answer, h) && find(free.begin(), free.end(), h) != free.end()) {
                hour = h;
                return true;
            }
            problem = "That time is not available. Please choose one of the free slots.\n";
        }
    }

    bool askPlayers(int groundId, int& players) {
        int capacity = bookings.findGround(groundId)->getCapacity();
        string problem = "";
        while (true) {
            string answer = ask(problem + "How many players? (1 to " + to_string(capacity) + "; the cost is shared between them)");
            if (answer == "stop") return false;
            int n = (isNumber(answer) && answer.size() <= 3) ? atoi(answer.c_str()) : 0;
            if (n >= 1 && n <= capacity) {
                players = n;
                return true;
            }
            problem = "Please enter a number of players in the allowed range.\n";
        }
    }

    void doBooking() {
        say("Sure, let's book a slot. (Type 'stop' at any time to quit.)");

        string name, phone;
        int groundId, date, hour, players;
        if (!askName(name) || !askPhone(phone) || !askGround(groundId) || !askDate(groundId, date) ||
            !askHour(groundId, date, hour) || !askPlayers(groundId, players)) {
            say(stoppedText());
            return;
        }

        Ground* g = bookings.findGround(groundId);
        double total = g->rateForHour(hour);
        string summary = "Please check your booking:\n";
        summary += "  Name:    " + name + "\n";
        summary += "  Phone:   " + phone + "\n";
        summary += "  Ground:  " + g->getName() + "\n";
        summary += "  Date:    " + dateText(date) + "\n";
        summary += "  Time:    " + hourText(hour) + " - " + hourText(hour + 1) + (g->isPeak(hour) ? " (peak rate)" : " (off-peak rate)") + "\n";
        summary += "  Players: " + to_string(players) + "\n";
        summary += "  Total:   " + money(total);
        if (players > 1) summary += " (" + money(bookings.splitCost(total, players)) + " per player)";

        string answer = askYesNo(summary + "\nConfirm this booking? (yes/no)");
        if (answer == "stop") {
            say(stoppedText());
            return;
        }
        if (answer == "no") {
            say("Okay, nothing was booked. Type 'book' to start again.");
            return;
        }

        string error;
        int position = bookings.createBooking(name, phone, groundId, date, hour, players, error);
        if (position == -1) {
            say("Sorry, I could not save the booking: " + error);
            return;
        }
        Booking& b = bookings.getBooking(position);
        string reply = "Booking confirmed!\n  " + bookingLine(b) + "\n";
        if (b.getPlayers() > 1) reply += "  Each player pays " + money(b.getPerPlayer()) + ".\n";
        reply += "It is saved in bookings.csv. Please pay at the front desk. Keep your booking ID and phone number to cancel.";
        say(reply);
    }

    void doCancel() {
        say("Okay, let's cancel a booking. (Type 'stop' to quit.)");

        int position = -1;
        string problem = "";
        while (position == -1) {
            string answer = ask(problem + "What is your booking ID?");
            if (answer == "stop") {
                say(stoppedText());
                return;
            }
            int found = (isNumber(answer) && answer.size() <= 9) ? bookings.findBooking(atoi(answer.c_str())) : -1;
            if (found == -1) problem = "I could not find a booking with that ID.\n";
            else if (!bookings.getBooking(found).isActive()) problem = "That booking is already cancelled.\n";
            else position = found;
        }
        Booking& b = bookings.getBooking(position);

        string phone = "";
        problem = "";
        while (phone == "") {
            string answer = ask(problem + "Please enter the phone number used for the booking.");
            if (answer == "stop") {
                say(stoppedText());
                return;
            }
            string clean = bookings.cleanPhone(answer);
            if (clean != "" && clean == b.getPhone()) phone = clean;
            else problem = "That phone number does not match this booking.\n";
        }

        string answer = askYesNo(bookingLine(b) + "\nCancel this booking? (yes/no)");
        if (answer == "stop") {
            say(stoppedText());
            return;
        }
        if (answer == "no") {
            say("Okay, your booking was kept.");
            return;
        }
        string error;
        if (bookings.cancelBooking(b.getId(), phone, error)) say("Your booking was cancelled and the slot is free again.");
        else say("Sorry, I could not cancel it: " + error);
    }

    void doView() {
        string phone;
        if (!askPhone(phone)) {
            say(stoppedText());
            return;
        }
        vector<int> found = bookings.bookingsOfPhone(phone);
        if (found.empty()) {
            say("I found no bookings for that phone number.");
            return;
        }
        string reply = "Your bookings:";
        for (int position : found) reply += "\n  " + bookingLine(bookings.getBooking(position));
        say(reply);
    }

    void handleMessage(string message) {
        vector<string> tokens = kb.tokenize(message);

        bool has[8] = {false};
        for (string t : tokens) {
            int command = commands.find(t);
            if (command > 0) has[command] = true;
        }

        bool isQuestion = (message.find('?') != string::npos) || (!tokens.empty() && contains(questionWords, tokens[0]));
        int n = (int)tokens.size();

        if (has[CMD_EXIT] && n <= 3) {
            finished = true;
            say("Goodbye! Have a great game.");
        } else if (has[CMD_HELP] && n <= 3) {
            say(helpText());
        } else if (has[CMD_GREET] && n <= 3) {
            say(welcomeText());
        } else if (has[CMD_THANKS] && n <= 4) {
            say("You're welcome!");
        } else if (has[CMD_VIEW] && !isQuestion) {
            doView();
        } else if (has[CMD_CANCEL] && !isQuestion) {
            doCancel();
        } else if (has[CMD_BOOK] && !isQuestion) {
            doBooking();
        } else {
            answerQuestion(message, tokens);
        }
    }

public:
    Chatbot() {
        finished = false;
        inputEnded = false;

        addWords(commands, "book reserve", CMD_BOOK);
        addWords(commands, "cancel", CMD_CANCEL);
        addWords(commands, "bookings reservations", CMD_VIEW);
        addWords(commands, "help menu options", CMD_HELP);
        addWords(commands, "exit quit bye goodbye", CMD_EXIT);
        addWords(commands, "hi hello hey salam assalamualaikum", CMD_GREET);
        addWords(commands, "thanks thank thankyou shukriya", CMD_THANKS);

        sportNames = split("futsal football cricket badminton tennis snooker", ' ');
        addWords(sports, "futsal", 0);
        addWords(sports, "football soccer", 1);
        addWords(sports, "cricket", 2);
        addWords(sports, "badminton", 3);
        addWords(sports, "tennis pingpong", 4);
        addWords(sports, "snooker billiards", 5);

        questionWords = split("how what when where which who why can could do does is are will should may", ' ');
        quitWords = split("stop quit exit cancel menu abort", ' ');
    }

    bool load(string folder) { return kb.load(folder) && bookings.load(folder); }

    void run() {
        cout << "==============================================\n"
             << "   SPORTS COMPLEX HELPDESK\n"
             << "==============================================\n";
        say(welcomeText());
        while (!finished) {
            string line = readLine();
            if (inputEnded) break;
            if (line == "") say("Please type a question, or 'help' to see what I can do.");
            else handleMessage(line);
        }
    }
};
