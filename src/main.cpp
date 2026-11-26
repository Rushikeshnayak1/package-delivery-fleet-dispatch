#include "Application.h"
#include <iostream>
#include <string>
int main(int argc, char* argv[]) {
    try {
        if (argc > 1 && std::string(argv[1]) == "--benchmark") {
            Performance::benchmark(argc > 2 ? argv[2] : "evidence", std::cout); return 0;
        }
        if (argc > 1 && std::string(argv[1]) == "--help") {
            std::cout << "dispatch [data-directory]\ndispatch --benchmark [evidence-directory]\nC++17, single process, synthetic data only.\n"; return 0;
        }
        Application app(argc > 1 ? argv[1] : "data"); return app.run();
    } catch (const std::exception& e) { std::cerr << "Fatal: " << e.what() << '\n'; return 1; }
}
