#include "runtime_math_record_slot_observer.hpp"
#define FC_RUNTIME_MATH_RECORD_SLOT_TRACE(pc,cpu,fp,flags) (::slot_test::observe(pc,cpu,fp,flags))
#define apply_runtime_math_record_slot_4202a185_ordinary observed_record_slot
#include "runtime_math_record_slot_native.cpp"
