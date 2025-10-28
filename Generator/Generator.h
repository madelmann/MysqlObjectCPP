/*
 * src/Generator/Generate.h
 *
 * Declaration for the generate runner used by the Generator executable.
 *
 * The implementation (Generate.cpp) provides a small command-line parameter
 * parser which loads configuration (via ConfigLoader), applies CLI overrides,
 * constructs a CodeGenerator and runs the generation process.
 *
 * Public API:
 *   int run_generate(int argc, char** argv);
 *
 * The function returns 0 on success and non-zero on error.
 */

#pragma once

// Standard
#include <string>
#include <vector>

// Project (Common)
#include "../Common/ConfigLoader.h"
#include "../Common/Consts.h"

// Local generator
#include "CodeGenerator.h"

/// Run the generate workflow.
///
/// This function parses command-line arguments, loads/stores configuration
/// using ConfigLoader, fills `Config::` static members from the JSON file
/// and CLI overrides, and executes the CodeGenerator.
///
/// Recognized CLI options (long form, e.g. --database or --db):
///   --database <name>   : database/schema to connect to
///   --host <host>       : DB host (overrides config)
///   --output <folder>   : output folder for generated files
///   --password <pw>     : DB password
///   --port <number>     : DB port
///   --user <user>       : DB user
///   --version           : print program version and exit
///   --help              : print usage and exit
///
/// Return value:
///   0  - success
///  >0  - failure (exit codes may correspond to parse errors, I/O or DB errors)
int run_generate(int argc, char** argv);