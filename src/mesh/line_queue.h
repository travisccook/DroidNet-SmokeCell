// Fixed-slot line queue: the hand-off from WCB_Client's command callback (which runs on the
// Wi-Fi task) to loop(). Arduino-free so it is unit-tested on the host (test/test_line_queue.cpp).
// Copyright (c) 2026 Travis Cook. SPDX-License-Identifier: MIT
// From DroidNet-FlthyHPs. Changed here: a line that is too long is refused, not cut, and pushAlone().
//
// - No heap, no String: push() runs on the Wi-Fi task.
// - A full queue refuses the NEWEST line and counts it, so lines already accepted keep their order.
// - A line ends at the first NUL, '\r' or '\n'. One of LEN characters or more is refused whole and counted: cut short, it
//   could be another valid command.
// - Every index/slot access is between Lock::lock() and Lock::unlock(). NoLock is for the host;
//   the ESP32 build supplies a spinlock (src/mesh/mesh.h).
#pragma once
#include <stdint.h>
#include <string.h>

struct NoLock { void lock() {} void unlock() {} };

template <typename Lock, uint8_t SLOTS, uint8_t LEN>
class LineQueue {
 public:
  bool push(uint8_t sender, const char* line) { return add(sender, line, false); }
  // Empties the queue first, in one go: for "everything off", which has to get through a full queue, and after which
  // nothing that came before it may run.
  bool pushAlone(uint8_t sender, const char* line) { return add(sender, line, true); }

  bool pop(char* out, uint8_t* sender) {
    _lock.lock();
    bool ok = _count > 0;
    if (ok) {
      memcpy(out, _lines[_head], LEN);
      *sender = _senders[_head];
      _head = (uint8_t)((_head + 1) % SLOTS);
      _count--;
    }
    _lock.unlock();
    return ok;
  }

  // Discard everything queued; returns how many lines were dropped.
  uint8_t clear() {
    _lock.lock();
    uint8_t n = _count;
    _head = 0;
    _count = 0;
    _lock.unlock();
    return n;
  }

  uint16_t dropped() const { return _dropped; }

 private:
  bool add(uint8_t sender, const char* line, bool alone) {
    uint8_t n = 0;
    while (n < LEN && line[n] != '\0' && line[n] != '\r' && line[n] != '\n') n++;
    if (n == 0) return false;
    _lock.lock();
    if (alone) _count = 0;
    const bool ok = n < LEN && _count < SLOTS;
    if (ok) {
      const uint8_t slot = (uint8_t)((_head + _count) % SLOTS);
      memcpy(_lines[slot], line, n);
      _lines[slot][n] = '\0';
      _senders[slot] = sender;
      _count++;
    } else if (_dropped < 65535) {
      _dropped = (uint16_t)(_dropped + 1);   // volatile: read from the other task
    }
    _lock.unlock();
    return ok;
  }

  Lock _lock;
  char _lines[SLOTS][LEN] = {};
  uint8_t _senders[SLOTS] = {};
  uint8_t _head = 0;
  uint8_t _count = 0;
  volatile uint16_t _dropped = 0;
};
