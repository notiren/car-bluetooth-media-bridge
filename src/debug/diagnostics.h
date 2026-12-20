#pragma once

#if ENABLE_DIAGNOSTICS
#include <stddef.h>

void diagnosticsBegin();
void diagnosticsLoop();
void diagnosticsCommand(char command);
void diagnosticsPcm(size_t bytes);
#endif
