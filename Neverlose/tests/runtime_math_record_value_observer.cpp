#include "runtime_math_record_value_observer.hpp"
#define FC_RUNTIME_MATH_RECORD_VALUE_TRACE(pc,cpu,fp,flags) (::value_test::observe(pc,cpu,fp,flags))
#define apply_runtime_math_record_value_4203e007_ordinary observed_record_value
#include "runtime_math_record_value_native.cpp"
