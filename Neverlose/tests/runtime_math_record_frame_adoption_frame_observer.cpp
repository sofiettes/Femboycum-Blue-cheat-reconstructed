#include "runtime_math_record_frame_adoption_observer.hpp"
#ifndef FC_RECORD_FRAME_CHILD_SOURCE
#define FC_RECORD_FRAME_CHILD_SOURCE "../src/runtime_math_exception_frame_native.cpp"
#endif
#define FC_RUNTIME_MATH_EXCEPTION_FRAME_TRACE(pc,cpu,fp,flags) (::fc::record_frame_test_trace(true,pc,cpu,fp,flags,entered))
#define apply_runtime_math_exception_frame_41e02a10_ordinary observed_record_frame_child
#include FC_RECORD_FRAME_CHILD_SOURCE
