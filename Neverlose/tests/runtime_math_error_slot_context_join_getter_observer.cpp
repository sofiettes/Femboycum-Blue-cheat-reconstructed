#include "runtime_math_error_slot_context_join_observer.hpp"
#define FC_RUNTIME_MATH_CONTEXT_GETTER_TRACE(pc,cpu,fp,flags) (::join_test::observe(true,pc,cpu,fp,flags))
#define resolve_runtime_math_context_4203dc15_ordinary observed_getter
#include "runtime_math_context_getter_native.cpp"
