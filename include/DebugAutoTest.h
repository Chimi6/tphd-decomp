#ifndef DEBUG_AUTO_TEST_H
#define DEBUG_AUTO_TEST_H

#include <types.h>

// HD: an automatic test that the game starts when it is called with the test's name. It stays off otherwise.
bool DebugAutoTest_IsRunning();
void DebugAutoTest_Execute();

#endif /* DEBUG_AUTO_TEST_H */
