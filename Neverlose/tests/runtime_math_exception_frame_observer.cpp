#include "runtime_math_exception_frame_observer.hpp"
#define FC_RUNTIME_MATH_EXCEPTION_FRAME_TRACE(pc,cpu,fp,flags) (::frame_test::observe(pc,cpu,fp,flags))
#define apply_runtime_math_exception_frame_41e02a10_ordinary observed_exception_frame
#include "runtime_math_exception_frame_native.cpp"
