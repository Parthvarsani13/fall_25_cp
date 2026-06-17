/**
 * @file    cli.cpp
 * @author  Parth Varsani
 * @date    Dec 2nd, 2025
 * @brief   
 */

#include "cli.hpp"
#include <cstring>
#include <iostream>
#include <stdexcept>

namespace cp_project
{

    static DataStructure parse_ds(const char *arg)
    {
        // First-character dispatch, then strcmp – this avoids a big if-else chain
        switch (arg[0])
        {
        case 'S':
            if (std::strcmp(arg, "SGLStack") == 0)
                return DataStructure::SGL_STACK;
            if (std::strcmp(arg, "SGLQueue") == 0)
                return DataStructure::SGL_QUEUE;
            break;
        case 'T':
            if (std::strcmp(arg, "Treiber") == 0)
                return DataStructure::TREIBER_STACK;
            break;
        case 'M':
            if (std::strcmp(arg, "MSQ") == 0)
                return DataStructure::MS_QUEUE;
            break;
        case 'F':
            if (std::strcmp(arg, "FCStack") == 0)
                return DataStructure::FC_STACK;
            if (std::strcmp(arg, "FCQueue") == 0)
                return DataStructure::FC_QUEUE;
            break;
        default:
            break;
        }
        throw std::runtime_error(std::string("Unknown data structure: ") + arg);
    }

    void print_usage(const char *prog)
    {
        std::cout
            << "Usage:\n"
            << "  " << prog << " -t THREADS -i ITERATIONS --DS=SGLStack|SGLQueue|Treiber|MSQ|FCStack|FCQueue\n"
            << "Options:\n"
            << "  -t N           Number of threads (default 1)\n"
            << "  -i N           Iterations per thread (default 100000)\n"
            << "  --DS=NAME      Data structure to benchmark\n"
            << "  -h, --help     Show this help\n";
    }

    CLIOptions parse_arguments(int argc, char **argv)
    {
        CLIOptions opts;

        for (int i = 1; i < argc; ++i)
        {
            const char *arg = argv[i];

            if (std::strcmp(arg, "-t") == 0 && i + 1 < argc)
            {
                opts.threads = std::stoi(argv[++i]);
            }
            else if (std::strcmp(arg, "-i") == 0 && i + 1 < argc)
            {
                opts.iterations = std::stol(argv[++i]);
            }
            else if (std::strncmp(arg, "--DS=", 5) == 0)
            {
                opts.ds = parse_ds(arg + 5);
            }
            else if (std::strcmp(arg, "-h") == 0 || std::strcmp(arg, "--help") == 0)
            {
                print_usage(argv[0]);
                std::exit(0);
            }
            else
            {
                throw std::runtime_error(std::string("Unknown argument: ") + arg);
            }
        }

        if (!opts.ds.has_value())
        {
            throw std::runtime_error("Missing required argument: --DS=<data structure>");
        }
        if (opts.threads <= 0)
        {
            throw std::runtime_error("threads must be > 0");
        }
        if (opts.iterations <= 0)
        {
            throw std::runtime_error("iterations must be > 0");
        }

        return opts;
    }

} // namespace cp_project
