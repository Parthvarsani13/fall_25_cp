/**
 * @file    main.cpp
 * @author  Parth Varsani
 * @date    Dec 2nd, 2025
 * @brief   
 */

#include "cli.hpp"
#include "benchmark.hpp"

#include <iostream>

using namespace cp_project;

int main(int argc, char **argv)
{
    try
    {
        CLIOptions opts = parse_arguments(argc, argv);
        run_benchmark(opts);
    }
    catch (const std::exception &ex)
    {
        std::cerr << "[ERROR] " << ex.what() << "\n";
        print_usage(argv[0]);
        return 1;
    }
    return 0;
}
