#include <iostream>
#include <string>

int main(int argc, char* argv[]) {
    std::cout << "DataNRO HeadlessClient (vG-421WD MIPS32r2)" << std::endl;
    if (argc > 1) {
        std::cout << "Args:";
        for (int i = 1; i < argc; ++i) {
            std::cout << " " << argv[i];
        }
        std::cout << std::endl;
    }
    return 0;
}
