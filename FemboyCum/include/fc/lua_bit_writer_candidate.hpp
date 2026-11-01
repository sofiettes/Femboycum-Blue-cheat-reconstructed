#pragma once

extern "C" {
#include "lua.h"
}

namespace fc {

class ResearchBitWriter20;

// Call only inside a protected Lua boundary after the host has installed
// fc_research. Installs a newly authored, owned 20-byte writer factory.
void install_bit_writer_candidate(lua_State* state) noexcept;

// Candidate-only scoped-borrow policy; the historical retained-userdata ABI is
// unproved. Preparation/push may allocate and require a protected Lua boundary.
// Prepare before creating C++ owners that a Lua nonlocal exit could bypass.
void prepare_borrowed_bit_writer_candidate(lua_State* state) noexcept;
void push_borrowed_bit_writer_candidate(lua_State* state,
                                       ResearchBitWriter20& writer) noexcept;

// Nonallocating, non-erroring operations on a rooted prepared userdata. Only a
// fresh userdata can activate; retired or already active userdata cannot rebind.
// The caller keeps it strongly rooted and retires it on every guarded call exit
// before the borrowed writer dies. Retirement is idempotent, including after
// manual __gc, and never destroys the caller-owned writer.
bool activate_borrowed_bit_writer_candidate(lua_State* state, int index,
                                           ResearchBitWriter20& writer) noexcept;
void retire_borrowed_bit_writer_candidate(lua_State* state, int index) noexcept;

} // namespace fc
