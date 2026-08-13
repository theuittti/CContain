#pragma once
#include <Container.hpp>

// Parses CLI arguments into a ContainerConfig.
// Returns true on success. On failure, prints a diagnostic to stderr and
// returns false; config is left in an unspecified state.
bool parseArgs(int argc, char* argv[], ContainerConfig& config);
