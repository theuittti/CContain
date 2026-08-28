#pragma once

// Entry point for the CLI. argv[1] selects the subcommand ("run" is the
// only one so far), the rest are that subcommand's own arguments.
// Returns the process exit code.
//
// This is the seam for adding subcommands later (list/stop/exec/...)
// without main() growing into a monolith - see the command table in
// Commands.cpp.
int runCli(int argc, char* argv[]);
