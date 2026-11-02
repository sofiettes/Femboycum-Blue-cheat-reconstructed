#pragma once

#include "fc/candidate_population.hpp"
#include "fc/candidate_storage.hpp"
#include "fc/candidate_entry_collection.hpp"

namespace fc {

class UnsupportedCandidateConstructorPath final : public std::runtime_error {
public:
    explicit UnsupportedCandidateConstructorPath(const char* reason);
};

enum class CandidateConstructorFrameSite { Construction, RecordInitialization };

struct CandidateConstructorWorkingFrame {
    std::uint32_t token;
    std::span<std::uint8_t, 0xB8> bytes;
};

struct CandidateConstructorCollectionInputs {
    CandidateCollectionCallFrame frame;
    CandidateEntryCollectionEffects& effects;
    CandidateHistoryEffects& history;
};

class CandidateConstructorEffects : public CandidateStorageEffects {
public:
    // Mandatory actual incoming/working data locals for each invocation. This
    // is a separate B8-byte frame for the constructor and each nested record
    // initializer. Supply seeded live storage and its actual x86 token; no zero
    // or independent-call default is inferred. Active frames/argument storage
    // remain live with consistent token aliases until that invocation returns.
    // Reuse after return is explicit provider policy. Earlier writes survive
    // failures directly in these buffers, without copyback or array type-puns.
    virtual CandidateConstructorWorkingFrame working_frame(
        CandidateConstructorFrameSite site, std::uint32_t identity) = 0;
    // Actual array objects backing record tokens, consistent with bind_bytes.
    // A raw byte allocation may not be reinterpreted as a std::array object.
    virtual CandidateResultRecord& candidate_record(std::uint32_t token) = 0;
    virtual std::span<const std::uint8_t> reference_bytes(std::uint32_t token) = 0;
    virtual std::uint32_t thread_epoch() = 0;
    virtual std::uint32_t index_virtual28(std::uint32_t object_plus_8) = 0;
    virtual std::uint32_t context_41343b20(std::uint32_t index) = 0;
    virtual std::uint32_t history_413341e0_eax(std::uint32_t delta,
        std::uint32_t index) = 0;
    virtual std::uint32_t history_4135f0e0(std::uint32_t context,
        std::uint32_t raw_index) = 0;
    virtual void format_41bc0660(std::span<std::uint8_t> format,
        std::span<std::uint8_t> member, std::span<std::uint8_t> table,
        std::span<std::uint8_t> property) = 0;
    // Required pure inputs for the default real collector. Supply the actual
    // seeded native frame and bound actual dependencies; no successful result
    // or synthesized incoming bytes are inferred. Missing inputs fail lazily
    // when the constructor reaches414B4220, before that collector's stores.
    virtual CandidateConstructorCollectionInputs collection_inputs_414b4220(
        std::uint32_t output_descriptor);
    // The default calls the complete recovered collector directly. Existing
    // explicit actual-callee overrides remain supported. The supplied storage
    // resolves this caller's actual frame/argument aliases and external bytes;
    // the default forwards that same object through the real collector chain.
    // Collector itself initializes output0/4/8 before subsequent helper calls.
    // Four-byte native call padding is not an argument.
    virtual void collect_414b4220(std::uint32_t output_descriptor,
        std::uint32_t actor, std::uint8_t mode, std::uint32_t local_b,
        std::uint32_t local_a, CandidateStorageEffects& storage);
    // Explicit operative actual-callee route. The default obtains the same
    // required live collector inputs and calls the real baseline collection
    // graph with this bundle. No raw collector fallback is inferred.
    virtual void collect_baseline_414b4220(std::uint32_t output_descriptor,
        std::uint32_t actor, std::uint8_t mode, std::uint32_t local_b,
        std::uint32_t local_a, CandidateStorageEffects& storage,
        CandidateHistoryBaselineComponents& baseline);
};

struct CandidateConstructorComponents {
    CandidateGeometryMath& math;
    CandidatePopulationEffects& population;
};

// Complete305-row ordinary4148B3B0. Literal initial stores preserve incoming
// gaps1F,6C..BF,C1..C7,139..13B,16C..16F. Metadata rejection clears record0;
// valid metadata stores the raw virtual index and signed property>=2 else1.
// Actual initialized TLS guards and the zero-offset diagnostic path are retained.
std::uint32_t initialize_candidate_record_ordinary(std::uint32_t record,
    std::uint32_t actor, CandidateConstructorEffects& effects);

// Complete169-row ordinary414A4EC0 growth/insertion. Real initialization occurs
// before moving existing records; real candidate_storage move/destruction bodies
// own those policies. The actual actor-word pointee is read after allocation.
std::uint32_t append_candidate_record_ordinary(std::uint32_t descriptor,
    std::uint32_t position, std::uint32_t actor_word_pointer,
    CandidateConstructorEffects& effects);

// Complete411-row selected ordinary4149B660. Arguments point to seven live raw
// DWORDs: actor,A,B,reference,candidateDescriptor,modeWord,optionWord. Only the low
// mode/option bytes are consumed. Mode!=0 does not normalize option: raw XOR1,
// OR and CMP1 selection, position flags and live argument rereads stay native.
// Calls real record initialization/append/reserve/population and typed actual
// default collector and typed actual history helpers. Requested-count local90 overlaps the earlier
// formatter90..AF buffer; both use the same supplied working-frame bytes.
//
// Pure acquisition preserves inputs. Actual named calls may mutate valid live
// aliases or throw; earlier frame/record/allocation writes remain. Frame and
// argument token ranges resolve before external storage. Valid finite ranges,
// initialized TLS, index/length/header guards and nested component input domains
// are required. Native ABI/SEH/unwind/cold TLS and actual remaining runtime
// dependencies are outside this source projection.
void construct_candidates_ordinary(std::uint32_t arguments,
    CandidateConstructorComponents components, CandidateConstructorEffects& effects);

// The three owned ordinary constructor/initializer/append bodies have no
// direct wrapper startup byte changes. This entry shares their exact policy,
// connecting the actual default collector and population call to the operative
// implementations with required runtime inputs. All lazy bindings, raw options,
// shared arguments/frames and prior effects retain the raw-reference ordering.
void construct_candidates_baseline_ordinary(std::uint32_t arguments,
    CandidateConstructorComponents components, CandidateConstructorEffects& effects,
    CandidateHistoryBaselineComponents& baseline);

} // namespace fc
