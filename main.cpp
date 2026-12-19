#include "chatbot.h"

int main() {
    Chatbot bot;
    if (!bot.load("data")) {
        cout << "Cannot find the data files. Run the program from the project folder.\n";
        return 1;
    }
    bot.run();
    return 0;
}
