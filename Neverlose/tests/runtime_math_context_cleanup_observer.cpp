#include "runtime_math_context_cleanup_observer.hpp"
#ifndef FC_CONTEXT_CLEANUP_SOURCE
#define FC_CONTEXT_CLEANUP_SOURCE "runtime_math_context_cleanup_native.cpp"
#endif
#define FC_RUNTIME_MATH_CONTEXT_CLEANUP_TRACE(pc,cpu,fp,conditions) (::cleanup_fixture::trace(pc,cpu,fp,conditions,entered))
#define apply_runtime_math_context_cleanup_4204d331_ordinary observed_context_cleanup
#include FC_CONTEXT_CLEANUP_SOURCE
