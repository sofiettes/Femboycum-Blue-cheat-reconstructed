#include "runtime_math_record_frame_adoption_observer.hpp"
#ifndef FC_RECORD_FRAME_PARENT_SOURCE
#define FC_RECORD_FRAME_PARENT_SOURCE "../src/runtime_math_context_record_native.cpp"
#endif
#define FC_RUNTIME_MATH_CONTEXT_RECORD_TRACE(pc,cpu,fp,flags) (::fc::record_frame_test_trace(false,pc,cpu,fp,flags,entered))
#define apply_runtime_math_exception_frame_41e02a10_ordinary observed_record_frame_child
#define apply_runtime_math_context_record_4203dfb9_ordinary observed_record_frame_parent
#include FC_RECORD_FRAME_PARENT_SOURCE
