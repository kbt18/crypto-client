#include "mexc_client.h"

#include <exception>
#include <iostream>

int main() {
    try {
        mexc_client client{5};
        client.start();
    } catch (const std::exception& ex) {
        std::cerr << "Fatal error: " << ex.what() << std::endl;
        return 1;
    }

    return 0;
}
