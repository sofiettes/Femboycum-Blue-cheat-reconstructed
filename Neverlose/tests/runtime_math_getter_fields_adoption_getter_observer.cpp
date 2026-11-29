#include "runtime_math_getter_fields_adoption_observer.hpp"
#define FC_RUNTIME_MATH_CONTEXT_GETTER_TRACE(pc,cpu,fp,flags) (::adoption_test::observe(1,pc,cpu,fp,flags))
#define resolve_runtime_math_context_4203dc15_ordinary observed_adoption_getter
#define apply_runtime_math_context_fields_4203de01_ordinary observed_adoption_fields
#include "runtime_math_context_getter_native.cpp"
