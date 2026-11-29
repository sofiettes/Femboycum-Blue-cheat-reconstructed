#include "runtime_math_context_record_observer.hpp"
#define FC_RUNTIME_MATH_CONTEXT_RECORD_TRACE(pc,cpu,fp,flags) (::record_test::observe(pc,cpu,fp,flags))
#define apply_runtime_math_context_record_4203dfb9_ordinary observed_context_record
#include "runtime_math_context_record_native.cpp"
