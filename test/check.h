// Part of DroidNet-SmokeCell. Copyright (c) 2026 Travis Cook. SPDX-License-Identifier: GPL-3.0-only
// The whole test framework: CHECK counts, done() reports. After test/check.h in DroidNet-WLEDController (same author).
#pragma once
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <initializer_list>

inline int g_checks = 0, g_bad = 0;
#define CHECKF(x, ...) do { g_checks++; if (!(x)) { if (++g_bad <= 20) { printf("  FAIL %s:%d  %s   ", __FILE__, __LINE__, #x); printf(__VA_ARGS__); puts(""); } } } while (0)
#define CHECK(x) CHECKF(x, " ")
inline int done(const char* name) { printf("%-14s %8d checks, %d failed\n", name, g_checks, g_bad); return g_bad ? 1 : 0; }
