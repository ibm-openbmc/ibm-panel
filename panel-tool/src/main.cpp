#include <CLI/CLI.hpp>

int main(int argc, char** argv)
{
    CLI::App app{"Panel tool for performing panel related operations"};

    CLI11_PARSE(app, argc, argv);

    return 0;
}
