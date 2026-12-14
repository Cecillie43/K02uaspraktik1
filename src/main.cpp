#include "app.h"

#include <iostream>

int main() {
    k02::AppState state;
    return k02::runMenu(std::cin, std::cout, state);
}
