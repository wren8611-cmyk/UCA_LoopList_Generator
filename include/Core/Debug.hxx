#pragma once

#ifdef LISTGEN_DEBUG
  #include <cassert>
  #include <iostream>

  #define LG_ASSERT(x) assert(x)
  #define LG_DEBUG_PRINT(x) std::cerr << x << "\n"

#else
  #define LG_ASSERT(x) ((void)0)
  #define LG_DEBUG_PRINT(x) ((void)0)
#endif