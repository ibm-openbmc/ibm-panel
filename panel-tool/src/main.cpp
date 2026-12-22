#include <CLI/CLI.hpp>

int main(int argc, char** argv)
{
    CLI::App app{"Command line tool for simulating LCD panel functions"};

    CLI11_PARSE(app, argc, argv);

    return 0;
}
