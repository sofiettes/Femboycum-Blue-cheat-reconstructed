#include "runtime_math_getter_fields_adoption_observer.hpp"
#define FC_RUNTIME_MATH_CONTEXT_FIELDS_TRACE(pc,cpu,fp,flags) (::adoption_test::observe(2,pc,cpu,fp,flags))
#define apply_runtime_math_context_fields_4203de01_ordinary observed_adoption_fields
#include "runtime_math_context_fields_native.cpp"
