// Forced in front of every reference source: what clang lacks to compile it. Changes nothing in the reference.
#pragma once
#ifdef __cplusplus
extern "C" int isnan(double);
namespace std { using ::isnan; }
#endif
