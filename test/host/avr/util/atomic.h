#pragma once

#include <stdint.h>

// Model avr-libc's one-pass ATOMIC_BLOCK and restoration of the entire status register.
extern uint8_t fakeSreg;

struct ATOMIC_RESTORESTATE {
  const uint8_t saved = fakeSreg;
  bool active = true;

  ATOMIC_RESTORESTATE() {
    fakeSreg &= 0x7f;
  }
  ~ATOMIC_RESTORESTATE() {
    fakeSreg = saved;
  }
};

#define ATOMIC_BLOCK(policy) for (policy block; block.active; block.active = false)
