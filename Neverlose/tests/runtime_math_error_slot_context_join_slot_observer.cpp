#include "runtime_math_error_slot_context_join_observer.hpp"
#define FC_RUNTIME_MATH_ERROR_SLOT_TRACE(pc,cpu,fp,flags) (::join_test::observe(false,pc,cpu,fp,flags))
#define resolve_runtime_math_error_slot_42026fb4_ordinary observed_slot
#define set_runtime_math_error_code_42027255_ordinary observed_setter
#define resolve_runtime_math_context_4203dc15_ordinary observed_getter
#include "runtime_math_error_slot_native.cpp"
