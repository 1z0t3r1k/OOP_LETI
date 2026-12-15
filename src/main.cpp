#include "ConsoleApp.h"

int main(int, char* argv[]) {
    ConsoleApp app(std::filesystem::path(argv[0]).parent_path() / "levels.txt");
    app.run();
}
