#include "runtime_math_context_range_observer.hpp"
#ifndef FC_CONTEXT_RANGE_SOURCE
#define FC_CONTEXT_RANGE_SOURCE "runtime_math_context_range_native.cpp"
#endif
#define FC_RUNTIME_MATH_CONTEXT_RANGE_TRACE(pc,cpu,fp,flags) (::range_fixture::trace(pc,cpu,fp,flags,entered))
#define apply_runtime_math_context_range_4204d775_ordinary observed_context_range
#include FC_CONTEXT_RANGE_SOURCE
