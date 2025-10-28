#include <iostream>
#include "Generator.h"

int main(int argc, char** argv)
{
    try {
        // Delegate execution to the generate runner implemented in Generate.h/.cpp
        return run_generate(argc, argv);
    }
    catch (const std::exception& e) {
        std::cerr << "Exception: " << e.what() << std::endl;
        return -1;
    }
    catch (...) {
        std::cerr << "Exception: unknown error" << std::endl;
        return -1;
    }
}
