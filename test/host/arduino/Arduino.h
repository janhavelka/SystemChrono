#pragma once

#include <stdint.h>
#include <string>

using String = std::string;
uint32_t micros();
void noInterrupts();
void interrupts();
