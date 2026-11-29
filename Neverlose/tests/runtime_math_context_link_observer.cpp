#include "runtime_math_context_link_observer.hpp"
#define FC_RUNTIME_MATH_CONTEXT_LINK_TRACE(pc,cpu,fp,flags) (::link_test::observe(pc,cpu,fp,flags))
#define apply_runtime_math_context_link_4203ddb6_ordinary observed_context_link
#include "runtime_math_context_link_native.cpp"
