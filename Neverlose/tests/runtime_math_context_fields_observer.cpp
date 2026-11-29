#include "runtime_math_context_fields_observer.hpp"
#define apply_runtime_math_context_fields_4203de01_ordinary observed_context_fields
#define FC_RUNTIME_MATH_CONTEXT_FIELDS_TRACE(va,cpu,fp,conditions) ::fields_test::observe(va,cpu,fp,conditions)
#include "runtime_math_context_fields_native.cpp"
