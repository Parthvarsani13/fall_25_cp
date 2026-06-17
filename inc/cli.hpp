/**
 * @file    cli.hpp
 * @author  Parth Varsani
 * @date    Dec 2nd, 2025
 * @brief   
 */

#pragma once

#include <optional>
#include <string>

namespace cp_project
{

    enum class DataStructure
    {
        SGL_STACK,
        SGL_QUEUE,
        TREIBER_STACK,
        MS_QUEUE,
        FC_STACK,
        FC_QUEUE
    };

    struct CLIOptions
    {
        int threads = 1;
        long iterations = 100000;
        std::optional<DataStructure> ds;
    };

    CLIOptions parse_arguments(int argc, char **argv);
    void print_usage(const char *prog);

} // namespace cp_project
