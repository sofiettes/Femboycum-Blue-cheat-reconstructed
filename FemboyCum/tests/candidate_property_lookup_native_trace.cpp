#include "candidate_property_lookup_native_test_access.hpp"
#define lookup_property_41b89800_with_abi_ordinary fixture_only_property_outer
#define lookup_property_child_41b89240_with_abi_ordinary fixture_only_property_child
#define FC_PROPERTY_LOOKUP_SOURCE_TRACE(va) ::fc::property_tests::row(va)
#include "../src/candidate_property_lookup_native.cpp"
