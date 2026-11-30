#include "runtime_math_context_cleanup_d016_observer.hpp"
#include <algorithm>
#include <array>
#include <fstream>
#include <functional>
#include <iostream>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <stdexcept>
#include <vector>

// Finite authored inputs and literal outcomes; production is never an oracle.
namespace d016_fixture {
using namespace fc;
using U=std::uint32_t;using W=std::uint64_t;using Reg=CandidateNativeRegister;
using Bytes=std::vector<std::uint8_t>;using Call=CandidateNativeCallBoundary;using Phase=CandidateNativeCallPhase;
using Key=CandidateNativeFpFieldKey;using Field=CandidateNativeFpField;
constexpr U S=0x00120080,P=0x00200000,Q=0x00201000,R=0x00202000,Trel=0x0011A000;
constexpr U BP0=0x11223344,SI0=0x55667788,DI0=0x99AABBCC,Pop0=0xCAFEBABE;
constexpr U Incoming=0x69000B05,Marker=0x13579BDF,MarkerSP=0x00130080,Arg=0xA1B2C3D4,All=0x8D5;
constexpr Key cw{Field::X87ControlWord,0};
constexpr std::array<U,13> offsets{0xC,0x10,0x14,0x18,0x1C,0x20,0x24,0x38,0x3C,0x40,0x44,0x48,0x4C};
constexpr std::array<U,13> globals{0x424AE04C,0x424AE050,0x424AE054,0x424AE058,0x424AE05C,0x424AE060,0x424AE064,0x424AE078,0x424AE07C,0x424AE080,0x424AE084,0x424AE088,0x424AE08C};
constexpr std::array<U,13> loads{0x4204D027,0x4204D039,0x4204D04B,0x4204D05D,0x4204D06F,0x4204D081,0x4204D093,0x4204D0A5,0x4204D0B7,0x4204D0C9,0x4204D0DB,0x4204D0ED,0x4204D0FF};
constexpr std::array<U,13> cmps{0x4204D02A,0x4204D03C,0x4204D04E,0x4204D060,0x4204D072,0x4204D084,0x4204D096,0x4204D0A8,0x4204D0BA,0x4204D0CC,0x4204D0DE,0x4204D0F0,0x4204D102};
constexpr std::array<U,13> branches{0x4204D030,0x4204D042,0x4204D054,0x4204D066,0x4204D078,0x4204D08A,0x4204D09C,0x4204D0AE,0x4204D0C0,0x4204D0D2,0x4204D0E4,0x4204D0F6,0x4204D108};
constexpr std::array<U,13> pushes{0x4204D032,0x4204D044,0x4204D056,0x4204D068,0x4204D07A,0x4204D08C,0x4204D09E,0x4204D0B0,0x4204D0C2,0x4204D0D4,0x4204D0E6,0x4204D0F8,0x4204D10A};
constexpr std::array<U,13> calls{0x4204D033,0x4204D045,0x4204D057,0x4204D069,0x4204D07B,0x4204D08D,0x4204D09F,0x4204D0B1,0x4204D0C3,0x4204D0D5,0x4204D0E7,0x4204D0F9,0x4204D10B};
constexpr std::array<U,13> returns{0x4204D038,0x4204D04A,0x4204D05C,0x4204D06E,0x4204D080,0x4204D092,0x4204D0A4,0x4204D0B6,0x4204D0C8,0x4204D0DA,0x4204D0EC,0x4204D0FE,0x4204D110};
constexpr std::array<U,13> lefts{0x00000000,0x80000000,0x7FFFFFFF,0x00000010,0x00000100,0x00000001,0x00000000,0xFFFFFFFF,0x80000000,0x7FFFFFFF,0x00000011,0x80000010,0x00000100};
constexpr std::array<U,13> rights{0x00000001,0x00000001,0xFFFFFFFF,0x00000001,0x00000000,0x00000000,0xFFFFFFFF,0x00000001,0xFFFFFFFF,0x80000000,0x00000001,0x00000020,0x00000000};
constexpr std::array<U,13> cmp_literals{0x095,0x814,0x885,0x014,0x004,0x000,0x011,0x080,0x091,0x885,0x000,0x804,0x004};
const std::array<std::vector<U>,20> positive_calls{{{},{},{0},{1},{2},{3},{4},{5},{6},{7},{8},{9},{10},{11},{12},{0,1,2,3,4,5,6,7,8,9,10,11,12},{0,1},{12},{},{}}};
const std::array<std::vector<U>,20> positive_traces{{
{0x4204D016,0x4204D018,0x4204D019,0x4204D01B,0x4204D01C,0x4204D01F,0x4204D021,0x4204D111,0x4204D112,0x4204D113},
{0x4204D016,0x4204D018,0x4204D019,0x4204D01B,0x4204D01C,0x4204D01F,0x4204D021,0x4204D027,0x4204D02A,0x4204D030,0x4204D039,0x4204D03C,0x4204D042,0x4204D04B,0x4204D04E,0x4204D054,0x4204D05D,0x4204D060,0x4204D066,0x4204D06F,0x4204D072,0x4204D078,0x4204D081,0x4204D084,0x4204D08A,0x4204D093,0x4204D096,0x4204D09C,0x4204D0A5,0x4204D0A8,0x4204D0AE,0x4204D0B7,0x4204D0BA,0x4204D0C0,0x4204D0C9,0x4204D0CC,0x4204D0D2,0x4204D0DB,0x4204D0DE,0x4204D0E4,0x4204D0ED,0x4204D0F0,0x4204D0F6,0x4204D0FF,0x4204D102,0x4204D108,0x4204D111,0x4204D112,0x4204D113},
{0x4204D016,0x4204D018,0x4204D019,0x4204D01B,0x4204D01C,0x4204D01F,0x4204D021,0x4204D027,0x4204D02A,0x4204D030,0x4204D032,0x4204D033,0x4204D038,0x4204D039,0x4204D03C,0x4204D042,0x4204D04B,0x4204D04E,0x4204D054,0x4204D05D,0x4204D060,0x4204D066,0x4204D06F,0x4204D072,0x4204D078,0x4204D081,0x4204D084,0x4204D08A,0x4204D093,0x4204D096,0x4204D09C,0x4204D0A5,0x4204D0A8,0x4204D0AE,0x4204D0B7,0x4204D0BA,0x4204D0C0,0x4204D0C9,0x4204D0CC,0x4204D0D2,0x4204D0DB,0x4204D0DE,0x4204D0E4,0x4204D0ED,0x4204D0F0,0x4204D0F6,0x4204D0FF,0x4204D102,0x4204D108,0x4204D111,0x4204D112,0x4204D113},
{0x4204D016,0x4204D018,0x4204D019,0x4204D01B,0x4204D01C,0x4204D01F,0x4204D021,0x4204D027,0x4204D02A,0x4204D030,0x4204D039,0x4204D03C,0x4204D042,0x4204D044,0x4204D045,0x4204D04A,0x4204D04B,0x4204D04E,0x4204D054,0x4204D05D,0x4204D060,0x4204D066,0x4204D06F,0x4204D072,0x4204D078,0x4204D081,0x4204D084,0x4204D08A,0x4204D093,0x4204D096,0x4204D09C,0x4204D0A5,0x4204D0A8,0x4204D0AE,0x4204D0B7,0x4204D0BA,0x4204D0C0,0x4204D0C9,0x4204D0CC,0x4204D0D2,0x4204D0DB,0x4204D0DE,0x4204D0E4,0x4204D0ED,0x4204D0F0,0x4204D0F6,0x4204D0FF,0x4204D102,0x4204D108,0x4204D111,0x4204D112,0x4204D113},
{0x4204D016,0x4204D018,0x4204D019,0x4204D01B,0x4204D01C,0x4204D01F,0x4204D021,0x4204D027,0x4204D02A,0x4204D030,0x4204D039,0x4204D03C,0x4204D042,0x4204D04B,0x4204D04E,0x4204D054,0x4204D056,0x4204D057,0x4204D05C,0x4204D05D,0x4204D060,0x4204D066,0x4204D06F,0x4204D072,0x4204D078,0x4204D081,0x4204D084,0x4204D08A,0x4204D093,0x4204D096,0x4204D09C,0x4204D0A5,0x4204D0A8,0x4204D0AE,0x4204D0B7,0x4204D0BA,0x4204D0C0,0x4204D0C9,0x4204D0CC,0x4204D0D2,0x4204D0DB,0x4204D0DE,0x4204D0E4,0x4204D0ED,0x4204D0F0,0x4204D0F6,0x4204D0FF,0x4204D102,0x4204D108,0x4204D111,0x4204D112,0x4204D113},
{0x4204D016,0x4204D018,0x4204D019,0x4204D01B,0x4204D01C,0x4204D01F,0x4204D021,0x4204D027,0x4204D02A,0x4204D030,0x4204D039,0x4204D03C,0x4204D042,0x4204D04B,0x4204D04E,0x4204D054,0x4204D05D,0x4204D060,0x4204D066,0x4204D068,0x4204D069,0x4204D06E,0x4204D06F,0x4204D072,0x4204D078,0x4204D081,0x4204D084,0x4204D08A,0x4204D093,0x4204D096,0x4204D09C,0x4204D0A5,0x4204D0A8,0x4204D0AE,0x4204D0B7,0x4204D0BA,0x4204D0C0,0x4204D0C9,0x4204D0CC,0x4204D0D2,0x4204D0DB,0x4204D0DE,0x4204D0E4,0x4204D0ED,0x4204D0F0,0x4204D0F6,0x4204D0FF,0x4204D102,0x4204D108,0x4204D111,0x4204D112,0x4204D113},
{0x4204D016,0x4204D018,0x4204D019,0x4204D01B,0x4204D01C,0x4204D01F,0x4204D021,0x4204D027,0x4204D02A,0x4204D030,0x4204D039,0x4204D03C,0x4204D042,0x4204D04B,0x4204D04E,0x4204D054,0x4204D05D,0x4204D060,0x4204D066,0x4204D06F,0x4204D072,0x4204D078,0x4204D07A,0x4204D07B,0x4204D080,0x4204D081,0x4204D084,0x4204D08A,0x4204D093,0x4204D096,0x4204D09C,0x4204D0A5,0x4204D0A8,0x4204D0AE,0x4204D0B7,0x4204D0BA,0x4204D0C0,0x4204D0C9,0x4204D0CC,0x4204D0D2,0x4204D0DB,0x4204D0DE,0x4204D0E4,0x4204D0ED,0x4204D0F0,0x4204D0F6,0x4204D0FF,0x4204D102,0x4204D108,0x4204D111,0x4204D112,0x4204D113},
{0x4204D016,0x4204D018,0x4204D019,0x4204D01B,0x4204D01C,0x4204D01F,0x4204D021,0x4204D027,0x4204D02A,0x4204D030,0x4204D039,0x4204D03C,0x4204D042,0x4204D04B,0x4204D04E,0x4204D054,0x4204D05D,0x4204D060,0x4204D066,0x4204D06F,0x4204D072,0x4204D078,0x4204D081,0x4204D084,0x4204D08A,0x4204D08C,0x4204D08D,0x4204D092,0x4204D093,0x4204D096,0x4204D09C,0x4204D0A5,0x4204D0A8,0x4204D0AE,0x4204D0B7,0x4204D0BA,0x4204D0C0,0x4204D0C9,0x4204D0CC,0x4204D0D2,0x4204D0DB,0x4204D0DE,0x4204D0E4,0x4204D0ED,0x4204D0F0,0x4204D0F6,0x4204D0FF,0x4204D102,0x4204D108,0x4204D111,0x4204D112,0x4204D113},
{0x4204D016,0x4204D018,0x4204D019,0x4204D01B,0x4204D01C,0x4204D01F,0x4204D021,0x4204D027,0x4204D02A,0x4204D030,0x4204D039,0x4204D03C,0x4204D042,0x4204D04B,0x4204D04E,0x4204D054,0x4204D05D,0x4204D060,0x4204D066,0x4204D06F,0x4204D072,0x4204D078,0x4204D081,0x4204D084,0x4204D08A,0x4204D093,0x4204D096,0x4204D09C,0x4204D09E,0x4204D09F,0x4204D0A4,0x4204D0A5,0x4204D0A8,0x4204D0AE,0x4204D0B7,0x4204D0BA,0x4204D0C0,0x4204D0C9,0x4204D0CC,0x4204D0D2,0x4204D0DB,0x4204D0DE,0x4204D0E4,0x4204D0ED,0x4204D0F0,0x4204D0F6,0x4204D0FF,0x4204D102,0x4204D108,0x4204D111,0x4204D112,0x4204D113},
{0x4204D016,0x4204D018,0x4204D019,0x4204D01B,0x4204D01C,0x4204D01F,0x4204D021,0x4204D027,0x4204D02A,0x4204D030,0x4204D039,0x4204D03C,0x4204D042,0x4204D04B,0x4204D04E,0x4204D054,0x4204D05D,0x4204D060,0x4204D066,0x4204D06F,0x4204D072,0x4204D078,0x4204D081,0x4204D084,0x4204D08A,0x4204D093,0x4204D096,0x4204D09C,0x4204D0A5,0x4204D0A8,0x4204D0AE,0x4204D0B0,0x4204D0B1,0x4204D0B6,0x4204D0B7,0x4204D0BA,0x4204D0C0,0x4204D0C9,0x4204D0CC,0x4204D0D2,0x4204D0DB,0x4204D0DE,0x4204D0E4,0x4204D0ED,0x4204D0F0,0x4204D0F6,0x4204D0FF,0x4204D102,0x4204D108,0x4204D111,0x4204D112,0x4204D113},
{0x4204D016,0x4204D018,0x4204D019,0x4204D01B,0x4204D01C,0x4204D01F,0x4204D021,0x4204D027,0x4204D02A,0x4204D030,0x4204D039,0x4204D03C,0x4204D042,0x4204D04B,0x4204D04E,0x4204D054,0x4204D05D,0x4204D060,0x4204D066,0x4204D06F,0x4204D072,0x4204D078,0x4204D081,0x4204D084,0x4204D08A,0x4204D093,0x4204D096,0x4204D09C,0x4204D0A5,0x4204D0A8,0x4204D0AE,0x4204D0B7,0x4204D0BA,0x4204D0C0,0x4204D0C2,0x4204D0C3,0x4204D0C8,0x4204D0C9,0x4204D0CC,0x4204D0D2,0x4204D0DB,0x4204D0DE,0x4204D0E4,0x4204D0ED,0x4204D0F0,0x4204D0F6,0x4204D0FF,0x4204D102,0x4204D108,0x4204D111,0x4204D112,0x4204D113},
{0x4204D016,0x4204D018,0x4204D019,0x4204D01B,0x4204D01C,0x4204D01F,0x4204D021,0x4204D027,0x4204D02A,0x4204D030,0x4204D039,0x4204D03C,0x4204D042,0x4204D04B,0x4204D04E,0x4204D054,0x4204D05D,0x4204D060,0x4204D066,0x4204D06F,0x4204D072,0x4204D078,0x4204D081,0x4204D084,0x4204D08A,0x4204D093,0x4204D096,0x4204D09C,0x4204D0A5,0x4204D0A8,0x4204D0AE,0x4204D0B7,0x4204D0BA,0x4204D0C0,0x4204D0C9,0x4204D0CC,0x4204D0D2,0x4204D0D4,0x4204D0D5,0x4204D0DA,0x4204D0DB,0x4204D0DE,0x4204D0E4,0x4204D0ED,0x4204D0F0,0x4204D0F6,0x4204D0FF,0x4204D102,0x4204D108,0x4204D111,0x4204D112,0x4204D113},
{0x4204D016,0x4204D018,0x4204D019,0x4204D01B,0x4204D01C,0x4204D01F,0x4204D021,0x4204D027,0x4204D02A,0x4204D030,0x4204D039,0x4204D03C,0x4204D042,0x4204D04B,0x4204D04E,0x4204D054,0x4204D05D,0x4204D060,0x4204D066,0x4204D06F,0x4204D072,0x4204D078,0x4204D081,0x4204D084,0x4204D08A,0x4204D093,0x4204D096,0x4204D09C,0x4204D0A5,0x4204D0A8,0x4204D0AE,0x4204D0B7,0x4204D0BA,0x4204D0C0,0x4204D0C9,0x4204D0CC,0x4204D0D2,0x4204D0DB,0x4204D0DE,0x4204D0E4,0x4204D0E6,0x4204D0E7,0x4204D0EC,0x4204D0ED,0x4204D0F0,0x4204D0F6,0x4204D0FF,0x4204D102,0x4204D108,0x4204D111,0x4204D112,0x4204D113},
{0x4204D016,0x4204D018,0x4204D019,0x4204D01B,0x4204D01C,0x4204D01F,0x4204D021,0x4204D027,0x4204D02A,0x4204D030,0x4204D039,0x4204D03C,0x4204D042,0x4204D04B,0x4204D04E,0x4204D054,0x4204D05D,0x4204D060,0x4204D066,0x4204D06F,0x4204D072,0x4204D078,0x4204D081,0x4204D084,0x4204D08A,0x4204D093,0x4204D096,0x4204D09C,0x4204D0A5,0x4204D0A8,0x4204D0AE,0x4204D0B7,0x4204D0BA,0x4204D0C0,0x4204D0C9,0x4204D0CC,0x4204D0D2,0x4204D0DB,0x4204D0DE,0x4204D0E4,0x4204D0ED,0x4204D0F0,0x4204D0F6,0x4204D0F8,0x4204D0F9,0x4204D0FE,0x4204D0FF,0x4204D102,0x4204D108,0x4204D111,0x4204D112,0x4204D113},
{0x4204D016,0x4204D018,0x4204D019,0x4204D01B,0x4204D01C,0x4204D01F,0x4204D021,0x4204D027,0x4204D02A,0x4204D030,0x4204D039,0x4204D03C,0x4204D042,0x4204D04B,0x4204D04E,0x4204D054,0x4204D05D,0x4204D060,0x4204D066,0x4204D06F,0x4204D072,0x4204D078,0x4204D081,0x4204D084,0x4204D08A,0x4204D093,0x4204D096,0x4204D09C,0x4204D0A5,0x4204D0A8,0x4204D0AE,0x4204D0B7,0x4204D0BA,0x4204D0C0,0x4204D0C9,0x4204D0CC,0x4204D0D2,0x4204D0DB,0x4204D0DE,0x4204D0E4,0x4204D0ED,0x4204D0F0,0x4204D0F6,0x4204D0FF,0x4204D102,0x4204D108,0x4204D10A,0x4204D10B,0x4204D110,0x4204D111,0x4204D112,0x4204D113},
{0x4204D016,0x4204D018,0x4204D019,0x4204D01B,0x4204D01C,0x4204D01F,0x4204D021,0x4204D027,0x4204D02A,0x4204D030,0x4204D032,0x4204D033,0x4204D038,0x4204D039,0x4204D03C,0x4204D042,0x4204D044,0x4204D045,0x4204D04A,0x4204D04B,0x4204D04E,0x4204D054,0x4204D056,0x4204D057,0x4204D05C,0x4204D05D,0x4204D060,0x4204D066,0x4204D068,0x4204D069,0x4204D06E,0x4204D06F,0x4204D072,0x4204D078,0x4204D07A,0x4204D07B,0x4204D080,0x4204D081,0x4204D084,0x4204D08A,0x4204D08C,0x4204D08D,0x4204D092,0x4204D093,0x4204D096,0x4204D09C,0x4204D09E,0x4204D09F,0x4204D0A4,0x4204D0A5,0x4204D0A8,0x4204D0AE,0x4204D0B0,0x4204D0B1,0x4204D0B6,0x4204D0B7,0x4204D0BA,0x4204D0C0,0x4204D0C2,0x4204D0C3,0x4204D0C8,0x4204D0C9,0x4204D0CC,0x4204D0D2,0x4204D0D4,0x4204D0D5,0x4204D0DA,0x4204D0DB,0x4204D0DE,0x4204D0E4,0x4204D0E6,0x4204D0E7,0x4204D0EC,0x4204D0ED,0x4204D0F0,0x4204D0F6,0x4204D0F8,0x4204D0F9,0x4204D0FE,0x4204D0FF,0x4204D102,0x4204D108,0x4204D10A,0x4204D10B,0x4204D110,0x4204D111,0x4204D112,0x4204D113},
{0x4204D016,0x4204D018,0x4204D019,0x4204D01B,0x4204D01C,0x4204D01F,0x4204D021,0x4204D027,0x4204D02A,0x4204D030,0x4204D032,0x4204D033,0x4204D038,0x4204D039,0x4204D03C,0x4204D042,0x4204D044,0x4204D045,0x4204D04A,0x4204D04B,0x4204D04E,0x4204D054,0x4204D05D,0x4204D060,0x4204D066,0x4204D06F,0x4204D072,0x4204D078,0x4204D081,0x4204D084,0x4204D08A,0x4204D093,0x4204D096,0x4204D09C,0x4204D0A5,0x4204D0A8,0x4204D0AE,0x4204D0B7,0x4204D0BA,0x4204D0C0,0x4204D0C9,0x4204D0CC,0x4204D0D2,0x4204D0DB,0x4204D0DE,0x4204D0E4,0x4204D0ED,0x4204D0F0,0x4204D0F6,0x4204D0FF,0x4204D102,0x4204D108,0x4204D111,0x4204D112,0x4204D113},
{0x4204D016,0x4204D018,0x4204D019,0x4204D01B,0x4204D01C,0x4204D01F,0x4204D021,0x4204D027,0x4204D02A,0x4204D030,0x4204D039,0x4204D03C,0x4204D042,0x4204D04B,0x4204D04E,0x4204D054,0x4204D05D,0x4204D060,0x4204D066,0x4204D06F,0x4204D072,0x4204D078,0x4204D081,0x4204D084,0x4204D08A,0x4204D093,0x4204D096,0x4204D09C,0x4204D0A5,0x4204D0A8,0x4204D0AE,0x4204D0B7,0x4204D0BA,0x4204D0C0,0x4204D0C9,0x4204D0CC,0x4204D0D2,0x4204D0DB,0x4204D0DE,0x4204D0E4,0x4204D0ED,0x4204D0F0,0x4204D0F6,0x4204D0FF,0x4204D102,0x4204D108,0x4204D10A,0x4204D10B,0x4204D110,0x4204D111,0x4204D112,0x4204D113},
{0x4204D016,0x4204D018,0x4204D019,0x4204D01B,0x4204D01C,0x4204D01F,0x4204D021,0x4204D027,0x4204D02A,0x4204D030,0x4204D039,0x4204D03C,0x4204D042,0x4204D04B,0x4204D04E,0x4204D054,0x4204D05D,0x4204D060,0x4204D066,0x4204D06F,0x4204D072,0x4204D078,0x4204D081,0x4204D084,0x4204D08A,0x4204D093,0x4204D096,0x4204D09C,0x4204D0A5,0x4204D0A8,0x4204D0AE,0x4204D0B7,0x4204D0BA,0x4204D0C0,0x4204D0C9,0x4204D0CC,0x4204D0D2,0x4204D0DB,0x4204D0DE,0x4204D0E4,0x4204D0ED,0x4204D0F0,0x4204D0F6,0x4204D0FF,0x4204D102,0x4204D108,0x4204D111,0x4204D112,0x4204D113},
{0x4204D016,0x4204D018,0x4204D019,0x4204D01B,0x4204D01C,0x4204D01F,0x4204D021,0x4204D027,0x4204D02A,0x4204D030,0x4204D039,0x4204D03C,0x4204D042,0x4204D04B,0x4204D04E,0x4204D054,0x4204D05D,0x4204D060,0x4204D066,0x4204D06F,0x4204D072,0x4204D078,0x4204D081,0x4204D084,0x4204D08A,0x4204D093,0x4204D096,0x4204D09C,0x4204D0A5,0x4204D0A8,0x4204D0AE,0x4204D0B7,0x4204D0BA,0x4204D0C0,0x4204D0C9,0x4204D0CC,0x4204D0D2,0x4204D0DB,0x4204D0DE,0x4204D0E4,0x4204D0ED,0x4204D0F0,0x4204D0F6,0x4204D0FF,0x4204D102,0x4204D108,0x4204D111,0x4204D112,0x4204D113}
}};
std::size_t checks{};U ordinary_anchors{},observer_anchors{},ordinary_cases{},observer_cases{};bool construction{};
const char* stage="unrun";
std::set<U> positive_rows,constructed_rows;std::set<std::pair<U,U>> positive_edges,constructed_edges;
std::function<void(U,const Call&)> observer_callback;
struct AssertionFailure:std::runtime_error{using std::runtime_error::runtime_error;};
struct WriteFailure:std::runtime_error{using std::runtime_error::runtime_error;};
struct LowerFailure:std::runtime_error{using std::runtime_error::runtime_error;};
void require(bool ok,const char* why){++checks;if(!ok)throw AssertionFailure(why);}
template<class Fn>void missing(Fn fn,const char* why){bool hit=false;try{fn();}catch(const UnsupportedCandidateNativeAbiPath&){hit=true;}require(hit,why);}
struct Status{U known{},value{};bool operator==(const Status&)const=default;};
Status status(CandidateNativeConditionState& s){(void)s.read(0);Status out;for(U bit:{1u,4u,0x10u,0x40u,0x80u,0x800u})try{out.value|=s.read(bit);out.known|=bit;}catch(const UnsupportedCandidateNativeAbiPath&){}return out;}
Bytes encoded(U value){Bytes out;for(U n=0;n<4;++n)out.push_back(std::uint8_t(value>>(8*n)));return out;}
U decoded(std::span<const std::uint8_t> bytes){require(bytes.size()==4,"exact callback DWORD");U value=0;for(U n=0;n<4;++n)value|=U(bytes[n])<<(8*n);return value;}
enum class Role{Driver,Setup,Source,Import,Lower,Callback};
struct Write{Role role;Phase phase;U token;Bytes data;U done;bool operator==(const Write&)const=default;};
struct Import{Phase phase;U token;Bytes data;};
struct Effect{Role role;U token,value;bool operator==(const Effect&)const=default;};
struct Store final:CandidateStorageEffects {
 std::map<U,std::uint8_t> data;Bytes window;std::vector<Write> writes;std::vector<Import> imports;
 std::vector<std::pair<U,U>> reads;Role role=Role::Driver;bool inspection{};U source_ordinal{};
 std::optional<U> fail_ordinal,short_address;std::function<void(U)> after_read;
 void seed(U at,U value){const auto bytes=encoded(value);for(U n=0;n<4;++n)data[at+n]=bytes[n];}
 void omit(U at){for(U n=0;n<4;++n)data.erase(at+n);}
 U raw_word(U at)const{U value=0;for(U n=0;n<4;++n)value|=U(data.at(at+n))<<(8*n);return value;}
 bool absent(U at)const{for(U n=0;n<4;++n)if(data.contains(at+n))return false;return true;}
 std::span<std::uint8_t> bind_bytes(U,U)override{throw UnsupportedCandidateNativeAbiPath("directional fixture storage only");}
 std::span<const std::uint8_t> read_bytes(U at,U count)override{
  if(!inspection)reads.push_back({at,count});window.clear();
  for(U n=0;n<count;++n){if(!data.contains(at+n))throw UnsupportedCandidateNativeAbiPath("authored current byte absent");window.push_back(data.at(at+n));}
  if(!inspection&&short_address&&at==*short_address)window.pop_back();
  if(!inspection&&after_read)after_read(at);return window;
 }
 void write_bytes(U at,std::span<const std::uint8_t> input)override{
  const Bytes bytes(input.begin(),input.end());Role tag=role;Phase phase{};
  if(!imports.empty()){const auto job=imports.front();require(job.token==at&&job.data==bytes,"materialization equals immutable actual-phase input");tag=Role::Import;phase=job.phase;imports.erase(imports.begin());}
  const U ordinal=source_ordinal;if(tag==Role::Source)++source_ordinal;
  writes.push_back({tag,phase,at,bytes,0});const auto slot=writes.size()-1;
  for(U n=0;n<bytes.size();++n){if(tag==Role::Source&&fail_ordinal&&ordinal==*fail_ordinal&&n==2)throw WriteFailure("exact two-byte source write prefix");data[at+n]=bytes[n];++writes[slot].done;}
 }
 U allocate_41da7b7c(U)override{throw UnsupportedCandidateNativeAbiPath("no allocator");}
 void copy_4200c9a0(U,U,U)override{throw UnsupportedCandidateNativeAbiPath("no copy");}
 void dispose_41da7be5(U,U)override{throw UnsupportedCandidateNativeAbiPath("no dispose");}
 void dispose_aligned_41da7bf3(U,U,U)override{throw UnsupportedCandidateNativeAbiPath("no dispose");}
};
struct Reply{Phase phase{};std::map<Reg,U> gp;std::map<U,std::uint8_t> stack;};
void bind_word(Reply& reply,U at,U value){const auto bytes=encoded(value);for(U n=0;n<4;++n)reply.stack[at+n]=bytes[n];}
void omit_word(Reply& reply,U at){for(U n=0;n<4;++n)reply.stack.erase(at+n);}
struct Query{Phase phase;bool stack;U token,count;bool operator==(const Query&)const=default;};
struct Inputs final:CandidateNativeAbiInputs,CandidateNativeFpInputs {
 Store& store;explicit Inputs(Store& value):store(value){};std::map<W,Reply> replies;std::vector<Query> queries;Bytes window;
 U initial_fp{},returned_fp{},initial_fs{},returned_fs{};std::optional<Phase> setup_phase;
 std::optional<U> short_stack;std::function<void(Phase,Reg)> gp_hook;
 const Reply& reply(Phase p){if(!replies.contains(p.ordinal)||replies.at(p.ordinal).phase!=p)throw UnsupportedCandidateNativeAbiPath("exact actual returned phase absent");return replies.at(p.ordinal);}
 U register_after_call(Phase p,Reg reg)override{queries.push_back({p,false,U(reg),0});const auto& values=reply(p).gp;if(!values.contains(reg))throw UnsupportedCandidateNativeAbiPath("specific returned GP absent");const U captured=values.at(reg);if(gp_hook)gp_hook(p,reg);return captured;}
 std::span<const std::uint8_t> stack_bytes_after_call(Phase p,U at,U count)override{
  queries.push_back({p,true,at,count});const auto& cells=reply(p).stack;window.clear();for(U n=0;n<count;++n){if(!cells.contains(at+n))throw UnsupportedCandidateNativeAbiPath("specific current returned byte absent");window.push_back(cells.at(at+n));}
  if(short_stack&&at==*short_stack)window.pop_back();if(window.size()==count)store.imports.push_back({p,at,window});return window;
 }
 U exception_chain_head_at_entry()override{++initial_fs;throw UnsupportedCandidateNativeAbiPath("initial FS input deliberately absent");}
 U exception_chain_head_after_call(Phase)override{++returned_fs;throw UnsupportedCandidateNativeAbiPath("returned FS input deliberately absent");}
 std::span<const std::uint8_t> bytes_at_entry(Key,U,U)override{++initial_fp;throw UnsupportedCandidateNativeAbiPath("initial FP input deliberately absent");}
 std::span<const std::uint8_t> bytes_after_call(Phase,Key,U,U)override{++returned_fp;throw UnsupportedCandidateNativeAbiPath("returned FP input deliberately absent");}
};
struct Scenario;
struct Lower final:RuntimeMathContextCleanupD016NativeUnresolvedCallBindings{
 Scenario& owner;explicit Lower(Scenario& value):owner(value){}
 void unresolved_direct_call(RuntimeMathContextCleanupD016NativeEvidenceCallee,const CandidateNativeMathReporterContext&)override;
};
struct Scenario {
 Store store;Inputs input;CandidateNativeAbiState cpu;CandidateNativeFpState fp;CandidateNativeConditionState flags;Lower lower;
 U profile,mode{},negative{},context=P,last_pc{};bool observed{},changed{};
 std::vector<U> selected_calls;std::array<U,13> bases{},payloads{},cmp_flags{};
 std::vector<Call> actual_calls;std::vector<U> actual_stages;Call entered{},setup{};
 std::optional<CandidateNativeDeferredWord> held_sp;std::unique_ptr<CandidateNativeFpReadView> fp_view;
 std::map<U,std::uint8_t> initial_bytes;std::vector<U> seen;std::optional<U> previous;
 std::vector<Effect> effects;std::function<void(Reply&,U)> alter_reply;
 Scenario(U selected=2,std::optional<Reg> absent={})
 :input(store),cpu(store,{0x100000,0x140000,"constructed D016 stack evidence envelope"},input,16016),fp(input,16016),flags(16016),lower(*this),profile(selected),selected_calls(positive_calls[selected]){
  context=selected==0?0:selected==18?0xFFFFFFB0:selected==19?0xFFFFFFD0:P;
  bases.fill(context);for(U i=0;i<13;++i){payloads[i]=i+1;cmp_flags[i]=0x44;store.seed(globals[i],i+1);}
  for(U i:selected_calls){payloads[i]=lefts[i];cmp_flags[i]=cmp_literals[i];store.seed(globals[i],rights[i]);}
  if(selected==16){bases.fill(R);bases[0]=P;bases[1]=Q;payloads[0]=0;payloads[1]=0x80000000;cmp_flags[0]=0x95;cmp_flags[1]=0x814;}
  if(context)for(U i=0;i<13;++i)store.seed(bases[i]+offsets[i],payloads[i]);
  if(selected==16)store.seed(P+offsets[1],rights[1]);
  cpu.define_register(Reg::Esp,S+4);if(absent!=Reg::Ebp)cpu.define_register(Reg::Ebp,BP0);if(absent!=Reg::Esi)cpu.define_register(Reg::Esi,SI0);if(absent!=Reg::Edi)cpu.define_register(Reg::Edi,DI0);
  cpu.define_exception_chain_head(0x00AABBCC);const std::array<std::uint8_t,2> control{0x7F,3};fp.write_field(cw,0,control);
  flags.apply({All,All,0});store.seed(S+4,context);
  for(U at:{S-16,S-12})store.seed(at,0xCCBBAA99);
 }
 void effect(Role role,U at,U value){effects.push_back({role,at,value});const auto old=store.role;store.role=role;store.write_bytes(at,encoded(value));store.role=old;}
 U final_sp()const{return profile==17?Trel:S-12;}
 U next_esi(U selected_stage)const{return bases[std::min(selected_stage+1,12u)];}
 std::vector<U> trace_oracle()const{
  if(mode==0)return positive_traces.at(profile);
  std::vector<U> out{0x4204D016,0x4204D018,0x4204D019,0x4204D01B,0x4204D01C,0x4204D01F,0x4204D021};
  if(context)for(U i=0;i<13;++i){out.push_back(loads[i]);out.push_back(cmps[i]);out.push_back(branches[i]);if(std::find(selected_calls.begin(),selected_calls.end(),i)!=selected_calls.end()){out.push_back(pushes[i]);out.push_back(calls[i]);out.push_back(returns[i]);}}
  out.insert(out.end(),{0x4204D111,0x4204D112,0x4204D113});return out;
 }
 void enter(){
  initial_bytes=store.data;
  if(mode==3){store.role=Role::Setup;cpu.write_stack_bytes(context+offsets[0],encoded(Arg));}
  if(mode==4){
   store.role=Role::Setup;cpu.define_register(Reg::Esp,S+0x104);setup=cpu.begin_call(0x69000A00,5);input.setup_phase=setup.phase;
   Reply r;r.phase=setup.phase;r.gp={{Reg::Esp,S-8}};bind_word(r,S+4,context);require(input.replies.emplace(setup.phase.ordinal,std::move(r)).second,"setup owns its authentic immutable phase input");
   CandidateNativeOpaqueFpCall setup_joint(setup,cpu,fp,flags);setup_joint.complete();held_sp.emplace(cpu.reg(Reg::Esp));
   cpu.define_register(Reg::Esp,S+4);cpu.define_register(Reg::Ebp,BP0);cpu.define_register(Reg::Esi,SI0);cpu.define_register(Reg::Edi,DI0);
   cpu.define_exception_chain_head(0x00AABBCC);const std::array<std::uint8_t,2> control{0x7F,3};fp.write_field(cw,0,control);flags.apply({All,All,0});
  }
  store.role=Role::Driver;entered=cpu.begin_call(0x69000B00,5);require(entered.entry_esp==S&&entered.return_eip==Incoming&&store.raw_word(S)==Incoming,"actual driver publishes and issues genuine entered call");fp_view=fp.snapshot_view();
 }
 void install_hooks(){
  store.after_read=[&](U at){
   if(changed)return;
   if(mode==2&&at==globals[0]){changed=true;cpu.define_register(Reg::Eax,Marker);effect(Role::Callback,at,0);}
   if(mode==4&&at==globals[0]){require(held_sp.has_value(),"authentic setup ESP descriptor retained");cpu.reg(Reg::Esp)=*held_sp;changed=true;}
   if(mode==5&&at==P+offsets[0]){changed=true;cpu.define_register(Reg::Esi,Q);}
  };
  input.gp_hook=[&](Phase phase,Reg reg){if(mode==4&&phase==setup.phase&&reg==Reg::Esp){require(changed,"setup ESP is first resolved after source global callback");require(store.source_ordinal==2,"setup ESP provider occurs at reached first argument PUSH");cpu.define_register(Reg::Esp,MarkerSP);cpu.define_register(Reg::Eax,Marker);}};
 }
 void run(bool watch){
  observed=watch;if(construction){if(watch)++observer_cases;else ++ordinary_cases;}seen.clear();previous.reset();store.role=Role::Source;install_hooks();
  observer_callback=[&](U pc,const Call& actual){
   require(actual.phase==entered.phase&&actual.instruction==entered.instruction&&actual.return_eip==entered.return_eip,"observer receives actual lexical entered boundary");
   const auto expected=trace_oracle();require(seen.size()<expected.size()&&seen.size()<88&&pc==expected[seen.size()],"exact finite original-PC trace prefix");seen.push_back(pc);last_pc=pc;
   (construction?constructed_rows:positive_rows).insert(pc);if(previous)(construction?constructed_edges:positive_edges).insert({*previous,pc});previous=pc;
   if(pc==0x4204D021){const U value=context==0?0x44:(context==0xFFFFFFB0||context==0xFFFFFFD0)?0x80:mode==3?0:4;require(status(flags)==Status{0x8C5,value},"literal TEST flags, CF/OF zero and AF unavailable");}
   for(U i=0;i<13;++i)if(pc==branches[i])require(status(flags)==Status{All,cmp_flags[i]},"literal all-six current CMP flags before ZF-only branch");
  };
  try{if(watch)observed_context_cleanup_d016(entered,cpu,fp,flags,lower);else apply_runtime_math_context_cleanup_4204d016_ordinary(entered,cpu,fp,flags,lower);}
  catch(...){observer_callback={};previous.reset();throw;}observer_callback={};previous.reset();
  if(watch)require(seen==trace_oracle(),"complete finite original-PC trace");
 }
 void unused(){require(input.initial_fp==0&&input.returned_fp==0&&input.initial_fs==0&&input.returned_fs==0,"source performs no unused FP or FS provider acquisition");}
 void live(){require(cpu.reg(Reg::Esp).read_masked(0)==0&&flags.read(0)==0,"source guard leaves CPU/conditions live");require(fp_view->read_field(cw,0,0).size==0,"zero extent FP owner liveness");require(cpu.primitive_context(entered).call.phase==entered.phase,"actual entered source call remains current");unused();}
 std::vector<Query> query_oracle()const{
  std::vector<Query> out;if(mode==4){out.push_back({setup.phase,true,S+4,4});out.push_back({setup.phase,false,U(Reg::Esp),0});}
  for(std::size_t i=0;i<actual_calls.size();++i){const auto phase=actual_calls[i].phase;const U sp=(i+1==selected_calls.size())?final_sp():S-12;
   out.push_back({phase,false,U(Reg::Esp),0});out.push_back({phase,true,sp,4});if(actual_stages[i]<12)out.push_back({phase,false,U(Reg::Esi),0});
   if(i+1==selected_calls.size())for(U n=1;n<4;++n)out.push_back({phase,true,sp+4*n,4});}
  return out;
 }
 void queries(std::optional<std::size_t> prefix={}){auto out=query_oracle();if(prefix){require(*prefix<=out.size(),"finite authored query prefix");out.resize(*prefix);}require(input.queries==out,"exact actual-phase query order and no unused/later inputs");}
 std::vector<std::pair<U,U>> source_oracle()const{
  std::vector<std::pair<U,U>> out{{S-4,BP0},{S-8,SI0}};
  for(U n:selected_calls){out.push_back({S-12,payloads[n]});out.push_back({S-16,returns[n]});}return out;
 }
 void prefix(std::size_t complete,bool partial=false){
  const auto expected=source_oracle();std::vector<const Write*> own;for(const auto& w:store.writes)if(w.role==Role::Source)own.push_back(&w);
  require(own.size()==complete+(partial?1u:0u),"exact retained source publication count");
  for(std::size_t i=0;i<own.size();++i)require(own[i]->token==expected[i].first&&own[i]->data==encoded(expected[i].second)&&own[i]->done==(i<complete?4u:2u),"independent full intended DWORD, exact prefix and no later source write");
 }
 void backing(){
  auto expected=initial_bytes;const auto own=source_oracle();std::size_t source_index=0,effect_index=0;U drivers=0,setup_writes=0;
  for(const auto& event:store.writes){Bytes bytes;U token=event.token;
   if(event.role==Role::Source){require(source_index<own.size(),"source publication within literal oracle");token=own[source_index].first;bytes=encoded(own[source_index++].second);}
   else if(event.role==Role::Driver){require(++drivers==1,"one actual driver publication");token=S;bytes=encoded(entered.return_eip);}
   else if(event.role==Role::Setup){++setup_writes;if(mode==3){token=context+offsets[0];bytes=encoded(Arg);}else{require(mode==4,"only declared authentic setup publication");token=S+0x100;bytes=encoded(setup.return_eip);}}
   else if(event.role==Role::Lower||event.role==Role::Callback){require(effect_index<effects.size(),"only declared explicit lower/callback effect");const auto& x=effects[effect_index++];require(event.role==x.role,"explicit effect provenance");token=x.token;bytes=encoded(x.value);}
   else{const auto& reply=input.reply(event.phase);for(U n=0;n<4;++n)bytes.push_back(reply.stack.at(token+n));require(event.done==4,"current import is exact complete supplied DWORD");}
   require(event.token==token&&event.data==bytes&&event.data.size()==4&&event.done<=4,"entire ordered DWORD journal matches independent given input/source role");
   for(U n=0;n<event.done;++n)expected[token+n]=bytes[n];
  }
  require(drivers==1&&setup_writes==((mode==3||mode==4)?1u:0u)&&effect_index==effects.size()&&store.imports.empty(),"all driver/setup/effect/import events accounted exactly");
  require(store.data==expected,"complete backing and untouched failed-store suffix follow independent ordered spans");
 }
 void final(){  const auto sourceQueries=input.queries;const auto sourceReads=store.reads;const auto sourceWrites=store.writes;const auto sourceEffects=effects;const auto sourceData=store.data;
  require(actual_stages==selected_calls,"only authored actual lower sites execute");prefix(2+2*selected_calls.size());queries();unused();
  require(cpu.reg(Reg::Esp).read()==(selected_calls.empty()?S+4:final_sp()+16)&&cpu.reg(Reg::Esi).read()==SI0&&cpu.reg(Reg::Ebp).read()==BP0,"current saved-register and checked RET packet drives exact final ESP");
  if(selected_calls.empty()){require(cpu.reg(Reg::Edi).read()==DI0,"unused initial EDI remains known without opaque phase");const auto value=fp.read_field(cw,0,2);require(value.size==2&&value.bytes[0]==0x7F&&value.bytes[1]==3,"call-free source preserves known FP control");require(cpu.exception_chain_head()==0x00AABBCC,"call-free source preserves modeled FS0");}
  else{require(cpu.reg(Reg::Ecx).read()==Pop0+U(selected_calls.size()-1),"current returned POP ECX differs from historical argument");for(std::size_t i=0;i<actual_calls.size();++i){const auto& r=input.replies.at(actual_calls[i].phase.ordinal);require(r.gp.size()==(actual_stages[i]<12?2u:1u)&&r.stack.size()==(i+1==actual_calls.size()?16u:4u),"minimal current GP and sparse stack packet without unused preservation");}}
  const Status expected=context==0?Status{0x8C5,0x44}:(!selected_calls.empty()&&selected_calls.back()==12)?Status{}:Status{All,0x44};require(status(flags)==expected,"final reached known flags or normal opaque unknown state");
  backing();missing([&]{(void)cpu.primitive_context(entered);},"own actual RET0 closes entered source call");unused();
  require(input.queries==sourceQueries&&store.reads==sourceReads&&store.data==sourceData&&store.writes==sourceWrites&&effects==sourceEffects,"successful-source snapshot stays distinct from final inspectors");
 }
};
struct Inspect{Store& store;explicit Inspect(Store& value):store(value){store.inspection=true;}~Inspect(){store.inspection=false;}};
void Lower::unresolved_direct_call(RuntimeMathContextCleanupD016NativeEvidenceCallee evidence,const CandidateNativeMathReporterContext& context){
 auto& c=owner;const std::size_t index=c.actual_calls.size();require(index<c.selected_calls.size(),"no unexpected callback or fabricated skipped site");const U selected=c.selected_calls[index];const Call call=context.native.call;c.actual_calls.push_back(call);c.actual_stages.push_back(selected);Inspect inspect(c.store);
 require(evidence==RuntimeMathContextCleanupD016NativeEvidenceCallee::Direct4203d838&&U(evidence)==0x4203D838,"explicit direct evidence target only");
 require(call.instruction==calls[selected]&&call.return_eip==returns[selected]&&call.pre_call_esp==S-12&&call.entry_esp==S-16,"actual reached CALL5 site/current physical stack geometry");
 require(call.phase.invocation==c.entered.phase.invocation&&call.phase.ordinal==c.entered.phase.ordinal+index+1,"fresh actual phase relative to real source call");
 require(c.cpu.primitive_context(call).call.phase==call.phase,"callback owns actual current child");missing([&]{(void)c.cpu.primitive_context(c.entered);},"actual source parent rejected while its genuine lower child is current");
 require(decoded(context.native.storage.read_bytes(call.entry_esp,4))==returns[selected]&&decoded(context.native.storage.read_bytes(call.entry_esp+4,4))==c.payloads[selected],"real physical CALL return and captured argument DWORD");
 require(status(c.flags)==Status{All,c.cmp_flags[selected]},"ordinary callback independently checks preceding literal CMP flags");
 if(c.mode==2||c.mode==4)require(context.entry_gp.read_register(Reg::Eax)==Marker,"independent live EAX callback effect survives captured source operand");
 if(index==0){const auto control=c.fp.read_field(cw,0,2);require(control.size==2&&control.bytes[0]==0x7F&&control.bytes[1]==3,"known FP remains preserved until actual first opaque completion");}
 if(c.mode==1&&index==0)c.effect(Role::Lower,globals[1],0x33);
 if(c.store.fail_ordinal&&*c.store.fail_ordinal==27&&index==11)c.effect(Role::Lower,S-16,0xBBAA9988);
 if((c.negative==23&&index==0)||(c.negative==24&&index==12))throw LowerFailure("actual authored lower failure");
 const U sp=index+1==c.selected_calls.size()?c.final_sp():S-12;Reply r;r.phase=call.phase;r.gp={{Reg::Esp,sp}};if(selected<12)r.gp.emplace(Reg::Esi,c.next_esi(selected));bind_word(r,sp,Pop0+U(index));
 if(index+1==c.selected_calls.size()){bind_word(r,sp+4,SI0);bind_word(r,sp+8,BP0);bind_word(r,sp+12,c.entered.return_eip);}
 if(c.alter_reply)c.alter_reply(r,selected);require(c.input.replies.emplace(call.phase.ordinal,std::move(r)).second,"one immutable sparse input for this exact actual phase");
}
void positives(){
 for(bool watch:{false,true})for(U n=0;n<20;++n){Scenario c(n);c.enter();c.run(watch);c.final();
  if(watch)++observer_anchors;else ++ordinary_anchors;
  require(c.trace_oracle().size()==(n==0?10u:n==1||n==18||n==19?49u:n==15?88u:n==16?55u:52u),"independent finite positive visit total");
  if(n==0)require(c.store.reads==std::vector<std::pair<U,U>>{{S+4,4},{S-8,4},{S-4,4},{S,4}},"null route reads no object or comparison global");
  if(n==18)require(std::count(c.store.reads.begin(),c.store.reads.end(),std::pair<U,U>{0xFFFFFFFCu,4u})==1,"last legal flat DWORD uses one exact current four-byte read");
  if(n==19)for(U token:{0xFFFFFFF8u,0xFFFFFFFCu,0u,4u})require(c.store.absent(token)&&std::none_of(c.store.reads.begin(),c.store.reads.end(),[&](auto x){return x.first==token;}),"unselected wrapping gap stays absent and unread");
  if(n==16)require(std::none_of(c.store.reads.begin(),c.store.reads.end(),[](auto x){return x.first==P+offsets[1]||x.first==Q+offsets[2];}),"returned ESI selects Q/R fields without cached old-object reads");
 }
}
void callbacks(){
 construction=true;
 for(bool watch:{false,true})for(U mode=1;mode<=5;++mode){
  Scenario c;c.mode=mode;
  if(mode==1){c.selected_calls={0,1};c.payloads[1]=0x22;c.cmp_flags[1]=0x91;c.store.seed(P+offsets[1],0x22);c.store.seed(globals[1],0x22);}
  if(mode==2)c.payloads[0]=Marker;
  if(mode==3){c.context=S-0x1C;c.bases.fill(Q);c.bases[0]=c.context;c.payloads[0]=Arg;c.cmp_flags[0]=0x84;c.store.seed(S+4,c.context);c.store.seed(globals[0],0);for(U n=1;n<13;++n)c.store.seed(Q+offsets[n],n+1);}
  if(mode==5){c.selected_calls={1};c.bases.fill(R);c.bases[0]=P;c.bases[1]=Q;for(U n=0;n<13;++n)c.payloads[n]=n+1;c.payloads[1]=0x80000000;c.cmp_flags.fill(0x44);c.cmp_flags[1]=0x814;c.store.seed(P+offsets[0],1);c.store.seed(globals[0],1);c.store.seed(P+offsets[1],1);c.store.seed(Q+offsets[1],0x80000000);c.store.seed(globals[1],1);for(U n=2;n<13;++n)c.store.seed(R+offsets[n],n+1);}
  c.enter();c.run(watch);c.final();
  if(mode==1)require(c.store.raw_word(globals[1])==0x33&&c.actual_stages==std::vector<U>{0,1},"explicit lower mutation changes only the later current comparison");
  if(mode==2)require(c.changed&&c.store.raw_word(globals[0])==0&&std::count(c.store.reads.begin(),c.store.reads.end(),std::pair<U,U>{globals[0],4})==1,"CMP captures original global bytes once while backing and live EAX change");
  if(mode==3)require(c.store.raw_word(S-16)==returns[0]&&c.actual_stages==std::vector<U>{0},"physical CALL return overwrites aliased earlier field after actual payload acquisition");
  if(mode==4){require(c.changed&&c.store.absent(MarkerSP-4)&&c.actual_stages==std::vector<U>{0},"captured ESP/EAX source publication ignores independent live markers");require(std::count(c.input.queries.begin(),c.input.queries.end(),Query{c.setup.phase,false,U(Reg::Esp),0})==1,"authentic setup ESP resolves exactly once at the real argument PUSH");}
  if(mode==5)require(c.changed&&c.actual_stages==std::vector<U>{1}&&std::none_of(c.store.reads.begin(),c.store.reads.end(),[](auto x){return x.first==Q+offsets[0]||x.first==P+offsets[1];}),"field address stays captured while the next MOV uses actual fresh ESI");
 }
 construction=false;
}
// Frozen D016 plan3632 literals; no observed or producer-derived expectations.
constexpr std::array<U,24> rejection_pcs{0x4204D016u,0x4204D018u,0x4204D01Bu,0x4204D01Cu,0x4204D01Cu,0x4204D027u,0x4204D027u,0x4204D02Au,0x4204D02Au,0x4204D0FFu,0x4204D102u,0x4204D038u,0x4204D039u,0x4204D038u,0x4204D111u,0x4204D112u,0x4204D113u,0x4204D113u,0x4204D113u,0x4204D039u,0x4204D039u,0x4204D03Cu,0x4204D033u,0x4204D10Bu};
constexpr std::array<U,24> rejection_prefix{0u,0u,1u,2u,2u,2u,2u,2u,2u,2u,2u,4u,4u,4u,4u,4u,4u,4u,4u,4u,4u,4u,4u,28u};
constexpr std::array<U,24> rejection_callbacks{0u,0u,0u,0u,0u,0u,0u,0u,0u,0u,0u,1u,1u,1u,1u,1u,1u,1u,1u,1u,1u,1u,1u,13u};
constexpr std::array<U,24> rejection_queries{0u,0u,0u,0u,0u,0u,0u,0u,0u,0u,0u,1u,3u,2u,3u,4u,5u,5u,5u,3u,3u,3u,0u,36u};
const std::array<std::vector<std::pair<U,U>>,24> guard_read_prefixes{{
{}, // N01
{}, // N02
{}, // N03
{{0x00120084u,4u}}, // N04
{{0x00120084u,4u}}, // N05
{{0x00120084u,4u},{0x0020000Cu,4u}}, // N06
{{0x00120084u,4u},{0x0020000Cu,4u}}, // N07
{{0x00120084u,4u},{0x0020000Cu,4u},{0x424AE04Cu,4u}}, // N08
{{0x00120084u,4u},{0x0020000Cu,4u},{0x424AE04Cu,4u}}, // N09
{{0x00120084u,4u},{0x0020000Cu,4u},{0x424AE04Cu,4u},{0x00200010u,4u},{0x424AE050u,4u},{0x00200014u,4u},{0x424AE054u,4u},{0x00200018u,4u},{0x424AE058u,4u},{0x0020001Cu,4u},{0x424AE05Cu,4u},{0x00200020u,4u},{0x424AE060u,4u},{0x00200024u,4u},{0x424AE064u,4u},{0x00200038u,4u},{0x424AE078u,4u},{0x0020003Cu,4u},{0x424AE07Cu,4u},{0x00200040u,4u},{0x424AE080u,4u},{0x00200044u,4u},{0x424AE084u,4u},{0x00200048u,4u},{0x424AE088u,4u},{0x0020004Cu,4u}}, // N10
{{0x00120084u,4u},{0x0020000Cu,4u},{0x424AE04Cu,4u},{0x00200010u,4u},{0x424AE050u,4u},{0x00200014u,4u},{0x424AE054u,4u},{0x00200018u,4u},{0x424AE058u,4u},{0x0020001Cu,4u},{0x424AE05Cu,4u},{0x00200020u,4u},{0x424AE060u,4u},{0x00200024u,4u},{0x424AE064u,4u},{0x00200038u,4u},{0x424AE078u,4u},{0x0020003Cu,4u},{0x424AE07Cu,4u},{0x00200040u,4u},{0x424AE080u,4u},{0x00200044u,4u},{0x424AE084u,4u},{0x00200048u,4u},{0x424AE088u,4u},{0x0020004Cu,4u},{0x424AE08Cu,4u}}, // N11
{{0x00120084u,4u},{0x0020000Cu,4u},{0x424AE04Cu,4u}}, // N12
{{0x00120084u,4u},{0x0020000Cu,4u},{0x424AE04Cu,4u},{0x00120074u,4u}}, // N13
{{0x00120084u,4u},{0x0020000Cu,4u},{0x424AE04Cu,4u}}, // N14
{{0x00120084u,4u},{0x0020000Cu,4u},{0x424AE04Cu,4u},{0x00200010u,4u},{0x424AE050u,4u},{0x00200014u,4u},{0x424AE054u,4u},{0x00200018u,4u},{0x424AE058u,4u},{0x0020001Cu,4u},{0x424AE05Cu,4u},{0x00200020u,4u},{0x424AE060u,4u},{0x00200024u,4u},{0x424AE064u,4u},{0x00200038u,4u},{0x424AE078u,4u},{0x0020003Cu,4u},{0x424AE07Cu,4u},{0x00200040u,4u},{0x424AE080u,4u},{0x00200044u,4u},{0x424AE084u,4u},{0x00200048u,4u},{0x424AE088u,4u},{0x0020004Cu,4u},{0x424AE08Cu,4u},{0x00120074u,4u}}, // N15
{{0x00120084u,4u},{0x0020000Cu,4u},{0x424AE04Cu,4u},{0x00200010u,4u},{0x424AE050u,4u},{0x00200014u,4u},{0x424AE054u,4u},{0x00200018u,4u},{0x424AE058u,4u},{0x0020001Cu,4u},{0x424AE05Cu,4u},{0x00200020u,4u},{0x424AE060u,4u},{0x00200024u,4u},{0x424AE064u,4u},{0x00200038u,4u},{0x424AE078u,4u},{0x0020003Cu,4u},{0x424AE07Cu,4u},{0x00200040u,4u},{0x424AE080u,4u},{0x00200044u,4u},{0x424AE084u,4u},{0x00200048u,4u},{0x424AE088u,4u},{0x0020004Cu,4u},{0x424AE08Cu,4u},{0x00120074u,4u},{0x00120078u,4u}}, // N16
{{0x00120084u,4u},{0x0020000Cu,4u},{0x424AE04Cu,4u},{0x00200010u,4u},{0x424AE050u,4u},{0x00200014u,4u},{0x424AE054u,4u},{0x00200018u,4u},{0x424AE058u,4u},{0x0020001Cu,4u},{0x424AE05Cu,4u},{0x00200020u,4u},{0x424AE060u,4u},{0x00200024u,4u},{0x424AE064u,4u},{0x00200038u,4u},{0x424AE078u,4u},{0x0020003Cu,4u},{0x424AE07Cu,4u},{0x00200040u,4u},{0x424AE080u,4u},{0x00200044u,4u},{0x424AE084u,4u},{0x00200048u,4u},{0x424AE088u,4u},{0x0020004Cu,4u},{0x424AE08Cu,4u},{0x00120074u,4u},{0x00120078u,4u},{0x0012007Cu,4u}}, // N17
{{0x00120084u,4u},{0x0020000Cu,4u},{0x424AE04Cu,4u},{0x00200010u,4u},{0x424AE050u,4u},{0x00200014u,4u},{0x424AE054u,4u},{0x00200018u,4u},{0x424AE058u,4u},{0x0020001Cu,4u},{0x424AE05Cu,4u},{0x00200020u,4u},{0x424AE060u,4u},{0x00200024u,4u},{0x424AE064u,4u},{0x00200038u,4u},{0x424AE078u,4u},{0x0020003Cu,4u},{0x424AE07Cu,4u},{0x00200040u,4u},{0x424AE080u,4u},{0x00200044u,4u},{0x424AE084u,4u},{0x00200048u,4u},{0x424AE088u,4u},{0x0020004Cu,4u},{0x424AE08Cu,4u},{0x00120074u,4u},{0x00120078u,4u},{0x0012007Cu,4u},{0x00120080u,4u}}, // N18
{{0x00120084u,4u},{0x0020000Cu,4u},{0x424AE04Cu,4u},{0x00200010u,4u},{0x424AE050u,4u},{0x00200014u,4u},{0x424AE054u,4u},{0x00200018u,4u},{0x424AE058u,4u},{0x0020001Cu,4u},{0x424AE05Cu,4u},{0x00200020u,4u},{0x424AE060u,4u},{0x00200024u,4u},{0x424AE064u,4u},{0x00200038u,4u},{0x424AE078u,4u},{0x0020003Cu,4u},{0x424AE07Cu,4u},{0x00200040u,4u},{0x424AE080u,4u},{0x00200044u,4u},{0x424AE084u,4u},{0x00200048u,4u},{0x424AE088u,4u},{0x0020004Cu,4u},{0x424AE08Cu,4u},{0x00120074u,4u},{0x00120078u,4u},{0x0012007Cu,4u}}, // N19
{{0x00120084u,4u},{0x0020000Cu,4u},{0x424AE04Cu,4u},{0x00120074u,4u},{0x00000010u,4u}}, // N20
{{0x00120084u,4u},{0x0020000Cu,4u},{0x424AE04Cu,4u},{0x00120074u,4u},{0x00201010u,4u}}, // N21
{{0x00120084u,4u},{0x0020000Cu,4u},{0x424AE04Cu,4u},{0x00120074u,4u},{0x00200010u,4u},{0x424AE050u,4u}}, // N22
{{0x00120084u,4u},{0x0020000Cu,4u},{0x424AE04Cu,4u}}, // N23
{{0x00120084u,4u},{0x0020000Cu,4u},{0x424AE04Cu,4u},{0x00120074u,4u},{0x00200010u,4u},{0x424AE050u,4u},{0x00120074u,4u},{0x00200014u,4u},{0x424AE054u,4u},{0x00120074u,4u},{0x00200018u,4u},{0x424AE058u,4u},{0x00120074u,4u},{0x0020001Cu,4u},{0x424AE05Cu,4u},{0x00120074u,4u},{0x00200020u,4u},{0x424AE060u,4u},{0x00120074u,4u},{0x00200024u,4u},{0x424AE064u,4u},{0x00120074u,4u},{0x00200038u,4u},{0x424AE078u,4u},{0x00120074u,4u},{0x0020003Cu,4u},{0x424AE07Cu,4u},{0x00120074u,4u},{0x00200040u,4u},{0x424AE080u,4u},{0x00120074u,4u},{0x00200044u,4u},{0x424AE084u,4u},{0x00120074u,4u},{0x00200048u,4u},{0x424AE088u,4u},{0x00120074u,4u},{0x0020004Cu,4u},{0x424AE08Cu,4u}}, // N24
}};
struct GuardPacket {std::vector<std::pair<Reg,U>> known;std::vector<Reg> absent;std::vector<std::pair<Reg,U>> supplied_after_cutoff;Status flags;};
const std::array<GuardPacket,22> guard_packets{{
{{{Reg::Esp,0x00120080u},{Reg::Ebp,0x11223344u},{Reg::Esi,0x55667788u}},{Reg::Eax,Reg::Ebx,Reg::Ecx,Reg::Edx,Reg::Edi},{},{0x8D5u,0x8D5u}}, // N01
{{{Reg::Esp,0x00120080u},{Reg::Esi,0x55667788u},{Reg::Edi,0x99AABBCCu}},{Reg::Eax,Reg::Ebx,Reg::Ecx,Reg::Edx,Reg::Ebp},{},{0x8D5u,0x8D5u}}, // N02
{{{Reg::Esp,0x0012007Cu},{Reg::Ebp,0x0012007Cu},{Reg::Edi,0x99AABBCCu}},{Reg::Eax,Reg::Ebx,Reg::Ecx,Reg::Edx,Reg::Esi},{},{0x8D5u,0x8D5u}}, // N03
{{{Reg::Esp,0x00120078u},{Reg::Ebp,0x0012007Cu},{Reg::Esi,0x55667788u},{Reg::Edi,0x99AABBCCu}},{Reg::Eax,Reg::Ebx,Reg::Ecx,Reg::Edx},{},{0x8D5u,0x8D5u}}, // N04
{{{Reg::Esp,0x00120078u},{Reg::Ebp,0x0012007Cu},{Reg::Esi,0x55667788u},{Reg::Edi,0x99AABBCCu}},{Reg::Eax,Reg::Ebx,Reg::Ecx,Reg::Edx},{},{0x8D5u,0x8D5u}}, // N05
{{{Reg::Esp,0x00120078u},{Reg::Ebp,0x0012007Cu},{Reg::Esi,0x00200000u},{Reg::Edi,0x99AABBCCu}},{Reg::Eax,Reg::Ebx,Reg::Ecx,Reg::Edx},{},{0x8C5u,0x004u}}, // N06
{{{Reg::Esp,0x00120078u},{Reg::Ebp,0x0012007Cu},{Reg::Esi,0x00200000u},{Reg::Edi,0x99AABBCCu}},{Reg::Eax,Reg::Ebx,Reg::Ecx,Reg::Edx},{},{0x8C5u,0x004u}}, // N07
{{{Reg::Esp,0x00120078u},{Reg::Ebp,0x0012007Cu},{Reg::Esi,0x00200000u},{Reg::Edi,0x99AABBCCu},{Reg::Eax,0x00000000u}},{Reg::Ebx,Reg::Ecx,Reg::Edx},{},{0x8C5u,0x004u}}, // N08
{{{Reg::Esp,0x00120078u},{Reg::Ebp,0x0012007Cu},{Reg::Esi,0x00200000u},{Reg::Edi,0x99AABBCCu},{Reg::Eax,0x00000000u}},{Reg::Ebx,Reg::Ecx,Reg::Edx},{},{0x8C5u,0x004u}}, // N09
{{{Reg::Esp,0x00120078u},{Reg::Ebp,0x0012007Cu},{Reg::Esi,0x00200000u},{Reg::Edi,0x99AABBCCu},{Reg::Eax,0x0000000Cu}},{Reg::Ebx,Reg::Ecx,Reg::Edx},{},{0x8D5u,0x044u}}, // N10
{{{Reg::Esp,0x00120078u},{Reg::Ebp,0x0012007Cu},{Reg::Esi,0x00200000u},{Reg::Edi,0x99AABBCCu},{Reg::Eax,0x0000000Du}},{Reg::Ebx,Reg::Ecx,Reg::Edx},{},{0x8D5u,0x044u}}, // N11
{{},{Reg::Eax,Reg::Ebx,Reg::Ecx,Reg::Edx,Reg::Edi,Reg::Ebp,Reg::Esp},{{Reg::Esi,0x00200000u}},{0x000u,0x000u}}, // N12
{{{Reg::Esp,0x00120078u},{Reg::Ecx,0xCAFEBABEu}},{Reg::Eax,Reg::Ebx,Reg::Edx,Reg::Esi,Reg::Edi,Reg::Ebp},{},{0x000u,0x000u}}, // N13
{{{Reg::Esp,0x00120074u}},{Reg::Eax,Reg::Ebx,Reg::Ecx,Reg::Edx,Reg::Edi,Reg::Ebp},{{Reg::Esi,0x00200000u}},{0x000u,0x000u}}, // N14
{{{Reg::Esp,0x00120078u},{Reg::Ecx,0xCAFEBABEu}},{Reg::Eax,Reg::Ebx,Reg::Edx,Reg::Esi,Reg::Edi,Reg::Ebp},{},{0x000u,0x000u}}, // N15
{{{Reg::Esp,0x0012007Cu},{Reg::Ecx,0xCAFEBABEu},{Reg::Esi,0x55667788u}},{Reg::Eax,Reg::Ebx,Reg::Edx,Reg::Edi,Reg::Ebp},{},{0x000u,0x000u}}, // N16
{{{Reg::Esp,0x00120080u},{Reg::Ecx,0xCAFEBABEu},{Reg::Esi,0x55667788u},{Reg::Ebp,0x11223344u}},{Reg::Eax,Reg::Ebx,Reg::Edx,Reg::Edi},{},{0x000u,0x000u}}, // N17
{{{Reg::Esp,0x00120080u},{Reg::Ecx,0xCAFEBABEu},{Reg::Esi,0x55667788u},{Reg::Ebp,0x11223344u}},{Reg::Eax,Reg::Ebx,Reg::Edx,Reg::Edi},{},{0x000u,0x000u}}, // N18
{{{Reg::Esp,0x00120080u},{Reg::Ecx,0xCAFEBABEu},{Reg::Esi,0x55667788u},{Reg::Ebp,0x11223344u}},{Reg::Eax,Reg::Ebx,Reg::Edx,Reg::Edi},{},{0x000u,0x000u}}, // N19
{{{Reg::Esp,0x00120078u},{Reg::Ecx,0xCAFEBABEu},{Reg::Esi,0x00000000u}},{Reg::Eax,Reg::Ebx,Reg::Edx,Reg::Edi,Reg::Ebp},{},{0x000u,0x000u}}, // N20
{{{Reg::Esp,0x00120078u},{Reg::Ecx,0xCAFEBABEu},{Reg::Esi,0x00201000u}},{Reg::Eax,Reg::Ebx,Reg::Edx,Reg::Edi,Reg::Ebp},{},{0x000u,0x000u}}, // N21
{{{Reg::Esp,0x00120078u},{Reg::Ecx,0xCAFEBABEu},{Reg::Esi,0x00200000u},{Reg::Eax,0x00000002u}},{Reg::Ebx,Reg::Edx,Reg::Edi,Reg::Ebp},{},{0x000u,0x000u}}, // N22
}};
const std::array<std::vector<std::pair<U,U>>,5> partial_read_prefixes{{
{}, // W01
{}, // W02
{{0x00120084u,4u},{0x0020000Cu,4u},{0x424AE04Cu,4u}}, // W03
{{0x00120084u,4u},{0x0020000Cu,4u},{0x424AE04Cu,4u}}, // W04
{{0x00120084u,4u},{0x0020000Cu,4u},{0x424AE04Cu,4u},{0x00120074u,4u},{0x00200010u,4u},{0x424AE050u,4u},{0x00120074u,4u},{0x00200014u,4u},{0x424AE054u,4u},{0x00120074u,4u},{0x00200018u,4u},{0x424AE058u,4u},{0x00120074u,4u},{0x0020001Cu,4u},{0x424AE05Cu,4u},{0x00120074u,4u},{0x00200020u,4u},{0x424AE060u,4u},{0x00120074u,4u},{0x00200024u,4u},{0x424AE064u,4u},{0x00120074u,4u},{0x00200038u,4u},{0x424AE078u,4u},{0x00120074u,4u},{0x0020003Cu,4u},{0x424AE07Cu,4u},{0x00120074u,4u},{0x00200040u,4u},{0x424AE080u,4u},{0x00120074u,4u},{0x00200044u,4u},{0x424AE084u,4u},{0x00120074u,4u},{0x00200048u,4u},{0x424AE088u,4u},{0x00120074u,4u},{0x0020004Cu,4u},{0x424AE08Cu,4u}}, // W05
}};
const std::array<GuardPacket,5> partial_packets{{
{{{Reg::Esp,0x00120080u},{Reg::Ebp,0x11223344u},{Reg::Esi,0x55667788u},{Reg::Edi,0x99AABBCCu}},{Reg::Eax,Reg::Ebx,Reg::Ecx,Reg::Edx},{},{0x8D5u,0x8D5u}}, // W01
{{{Reg::Esp,0x0012007Cu},{Reg::Ebp,0x0012007Cu},{Reg::Esi,0x55667788u},{Reg::Edi,0x99AABBCCu}},{Reg::Eax,Reg::Ebx,Reg::Ecx,Reg::Edx},{},{0x8D5u,0x8D5u}}, // W02
{{{Reg::Esp,0x00120078u},{Reg::Ebp,0x0012007Cu},{Reg::Esi,0x00200000u},{Reg::Edi,0x99AABBCCu},{Reg::Eax,0xA1B2C3D4u}},{Reg::Ebx,Reg::Ecx,Reg::Edx},{},{0x8D5u,0x084u}}, // W03
{{{Reg::Esp,0x00120074u},{Reg::Ebp,0x0012007Cu},{Reg::Esi,0x00200000u},{Reg::Edi,0x99AABBCCu},{Reg::Eax,0x00000000u}},{Reg::Ebx,Reg::Ecx,Reg::Edx},{},{0x8D5u,0x095u}}, // W04
{{{Reg::Esp,0x00120074u},{Reg::Esi,0x00200000u},{Reg::Eax,0x00000100u},{Reg::Ecx,0xCAFEBAC9u}},{Reg::Ebx,Reg::Edx,Reg::Edi,Reg::Ebp},{},{0x8D5u,0x004u}}, // W05
}};
struct SourceCutoff {
 std::vector<Query> phase_queries;
 std::vector<std::pair<U,U>> storage_reads;
 std::vector<Write> writes;
 std::vector<Effect> effects;
 std::map<U,std::uint8_t> backing;
 std::array<U,4> unused_counts;
 U source_publications;
 bool no_pending_import;
};
SourceCutoff source_cutoff(const Scenario& c){return {c.input.queries,c.store.reads,c.store.writes,c.effects,c.store.data,{c.input.initial_fp,c.input.returned_fp,c.input.initial_fs,c.input.returned_fs},c.store.source_ordinal,c.store.imports.empty()};}
void inspector_window(Scenario& c,const SourceCutoff& before,const std::vector<Query>& expected){
 require(c.input.queries.size()==before.phase_queries.size()+expected.size(),"inspector GP retries are separate from exact snapshotted source acquisitions");
 require(std::equal(before.phase_queries.begin(),before.phase_queries.end(),c.input.queries.begin()),"source phase-query prefix is immutable after inspection");
 const std::vector<Query> actual(c.input.queries.begin()+static_cast<std::ptrdiff_t>(before.phase_queries.size()),c.input.queries.end());
 require(actual==expected,"explicit actual-phase inspector-only GP query window");
 require(c.store.reads==before.storage_reads&&c.store.data==before.backing,"GP/flag inspectors neither add source storage reads nor change backing");
 require(c.store.source_ordinal==before.source_publications&&c.store.writes.size()==before.writes.size()&&c.effects.size()==before.effects.size(),"all source/effect journals snapshotted before inspectors");
 for(std::size_t i=0;i<before.writes.size();++i){const auto& a=c.store.writes[i];const auto& b=before.writes[i];require(a.role==b.role&&a.phase==b.phase&&a.token==b.token&&a.data==b.data&&a.done==b.done,"inspector retains complete source/import/lower write journal");}
 for(std::size_t i=0;i<before.effects.size();++i){const auto& a=c.effects[i];const auto& b=before.effects[i];require(a.role==b.role&&a.token==b.token&&a.value==b.value,"inspector retains explicit effect journal");}
 require(before.unused_counts==std::array<U,4>{0,0,0,0}&&before.unused_counts==std::array<U,4>{c.input.initial_fp,c.input.returned_fp,c.input.initial_fs,c.input.returned_fs},"source FP/FS acquisition cutoff is zero and inspectors leave it distinct");
 require(before.no_pending_import&&c.store.imports.empty(),"no pending materialization is hidden by state inspection");
}
std::vector<Query> retained_packet(Scenario& c,const GuardPacket& packet,const SourceCutoff& before){std::set<Reg> covered;std::vector<Query> inspector;
 for(const auto& [reg,value]:packet.known){require(covered.insert(reg).second,"one literal retained GP expectation");require(c.cpu.reg(reg).read()==value,"exact retained source-known GP value at guard cutoff");}
 for(Reg reg:packet.absent){require(covered.insert(reg).second,"one literal unavailable GP expectation");missing([&]{(void)c.cpu.reg(reg).read();},"literal unavailable GP at guard cutoff cannot retain old initial data");if(!c.actual_calls.empty())inspector.push_back({c.actual_calls.back().phase,false,U(reg),0});}
 for(const auto& [reg,value]:packet.supplied_after_cutoff){require(covered.insert(reg).second,"one explicit unconsumed phase input");require(c.cpu.reg(reg).read()==value,"previously unconsumed GP comes from actual normal phase, not initial preservation");inspector.push_back({c.actual_calls.back().phase,false,U(reg),0});}
 require(covered.size()==8,"all eight GP known/unavailable states covered by finite literal packet");
 require(status(c.flags)==packet.flags,"literal retained condition knownness/value after guard cutoff");
 inspector_window(c,before,inspector);return inspector;
}
// D016 source cutoff and separate inspector window.

void rejected_inputs(){
 construction=true;
 for(bool watch:{false,true})for(U id=1;id<=24;++id){
  const U profile=id==10||id==11?1u:id>=15&&id<=19?14u:id==24?15u:2u;
  const auto absent=id==1?std::optional<Reg>{Reg::Edi}:id==2?std::optional<Reg>{Reg::Ebp}:id==3?std::optional<Reg>{Reg::Esi}:std::optional<Reg>{};
  Scenario c(profile,absent);c.negative=id;
  if(id==4||id==5){if(id==4)c.store.omit(S+4);else c.store.short_address=S+4;}
  if(id==6||id==7){if(id==6)c.store.omit(P+offsets[0]);else c.store.short_address=P+offsets[0];}
  if(id==8||id==9){if(id==8)c.store.omit(globals[0]);else c.store.short_address=globals[0];}
  if(id==10)c.store.omit(P+offsets[12]);
  if(id==11)c.store.omit(globals[12]);
  if(id==21)c.store.omit(Q+offsets[1]);
  if(id==22)c.store.omit(globals[1]);
  c.alter_reply=[&](Reply& r,U){const U sp=S-12;
   if(id==12)r.gp.erase(Reg::Esp);
   if(id==13)r.gp.erase(Reg::Esi);
   if(id==14)omit_word(r,sp);
   if(id>=15&&id<=17)omit_word(r,sp+4*(id-14));
   if(id==18)bind_word(r,sp+12,Incoming+4);
   if(id==19)c.input.short_stack=sp+12;
   if(id==20)r.gp[Reg::Esi]=0;
   if(id==21)r.gp[Reg::Esi]=Q;
  };
  c.enter();
  if(id==1){
   // MOV EDI,EDI copies metadata. Unavailable unused EDI is no source guard.
   c.run(watch);c.final();
   require(!c.actual_calls.empty(),"N01 reaches its authored normal lower packet without eager EDI acquisition");
   continue;
  }
  bool hit=false;
  try{c.run(watch);}catch(const UnsupportedCandidateNativeAbiPath&){hit=id<=22;}catch(const LowerFailure&){hit=id>=23;}
  require(hit,"exact authored guard/lower exception reached rather than another failure");
  if(watch)require(c.last_pc==rejection_pcs[id-1],"literal original rejection PC");
  const auto cutoff=source_cutoff(c); // Before any GP/condition/liveness inspector.
  c.prefix(rejection_prefix[id-1]);require(c.actual_calls.size()==rejection_callbacks[id-1],"no extra callback after rejected guard");
  require(cutoff.storage_reads==guard_read_prefixes[id-1],"literal ordered source backing reads including actual failing attempts");
  c.queries(rejection_queries[id-1]);require(c.input.queries==cutoff.phase_queries,"source phase-query snapshot before inspectors");c.backing();
  if(id<=22){const auto inspector=retained_packet(c,guard_packets[id-1],cutoff);c.live();inspector_window(c,cutoff,inspector);}
  else{
   for(Reg reg:{Reg::Eax,Reg::Ebx,Reg::Ecx,Reg::Edx,Reg::Esi,Reg::Edi,Reg::Ebp,Reg::Esp})missing([&]{(void)c.cpu.reg(reg).read_masked(0);},"actual lower throw poisons all eight GP owners");
   missing([&]{(void)c.flags.read(0);},"actual lower throw poisons conditions");
   missing([&]{(void)c.fp_view->read_field(cw,0,0);},"actual lower throw poisons FP");
   c.unused();inspector_window(c,cutoff,{});
  }
 }
 construction=false;
}

void partial_writes(){
 construction=true;constexpr std::array<U,5> failed{0,1,2,3,27};
 constexpr std::array<U,5> failure_pc{0x4204D018,0x4204D01B,0x4204D032,0x4204D033,0x4204D10B};
 for(bool watch:{false,true})for(U id=0;id<5;++id){
  Scenario c(id<2?1u:id==4?15u:2u);c.store.fail_ordinal=failed[id];
  if(id==2){c.payloads[0]=Arg;c.cmp_flags[0]=0x84;c.store.seed(P+offsets[0],Arg);c.store.seed(globals[0],0);}
  c.enter();bool hit=false;try{c.run(watch);}catch(const WriteFailure&){hit=true;}require(hit,"deliberate exact two-byte source write failure");
  if(watch)require(c.last_pc==failure_pc[id],"partial failure at literal original source row");
  const auto cutoff=source_cutoff(c); // Complete source journals before inspectors.
  c.prefix(failed[id],true);require(c.actual_calls.size()==(id==4?12u:0u),"failed CALL publication issues no child or binding");
  require(cutoff.storage_reads==partial_read_prefixes[id],"literal ordered partial-failure backing-read cutoff");
  c.queries(id==4?36u:0u);require(c.input.queries==cutoff.phase_queries,"partial source-phase cutoff precedes inspectors");c.backing();
  const auto inspector=retained_packet(c,partial_packets[id],cutoff);c.live();inspector_window(c,cutoff,inspector);
  if(id==4)require(c.store.data.at(S-14)==0xAA&&c.store.data.at(S-13)==0xBB,"failed I13 return keeps exact I12 effect suffix");
 }
 construction=false;
}

void exports(){
 const std::set<U> expected_rows{0x4204D016u,0x4204D018u,0x4204D019u,0x4204D01Bu,0x4204D01Cu,0x4204D01Fu,0x4204D021u,0x4204D027u,0x4204D02Au,0x4204D030u,0x4204D032u,0x4204D033u,0x4204D038u,0x4204D039u,0x4204D03Cu,0x4204D042u,0x4204D044u,0x4204D045u,0x4204D04Au,0x4204D04Bu,0x4204D04Eu,0x4204D054u,0x4204D056u,0x4204D057u,0x4204D05Cu,0x4204D05Du,0x4204D060u,0x4204D066u,0x4204D068u,0x4204D069u,0x4204D06Eu,0x4204D06Fu,0x4204D072u,0x4204D078u,0x4204D07Au,0x4204D07Bu,0x4204D080u,0x4204D081u,0x4204D084u,0x4204D08Au,0x4204D08Cu,0x4204D08Du,0x4204D092u,0x4204D093u,0x4204D096u,0x4204D09Cu,0x4204D09Eu,0x4204D09Fu,0x4204D0A4u,0x4204D0A5u,0x4204D0A8u,0x4204D0AEu,0x4204D0B0u,0x4204D0B1u,0x4204D0B6u,0x4204D0B7u,0x4204D0BAu,0x4204D0C0u,0x4204D0C2u,0x4204D0C3u,0x4204D0C8u,0x4204D0C9u,0x4204D0CCu,0x4204D0D2u,0x4204D0D4u,0x4204D0D5u,0x4204D0DAu,0x4204D0DBu,0x4204D0DEu,0x4204D0E4u,0x4204D0E6u,0x4204D0E7u,0x4204D0ECu,0x4204D0EDu,0x4204D0F0u,0x4204D0F6u,0x4204D0F8u,0x4204D0F9u,0x4204D0FEu,0x4204D0FFu,0x4204D102u,0x4204D108u,0x4204D10Au,0x4204D10Bu,0x4204D110u,0x4204D111u,0x4204D112u,0x4204D113u};
 const std::set<std::pair<U,U>> expected_edges{{0x4204D016u,0x4204D018u},{0x4204D018u,0x4204D019u},{0x4204D019u,0x4204D01Bu},{0x4204D01Bu,0x4204D01Cu},{0x4204D01Cu,0x4204D01Fu},{0x4204D01Fu,0x4204D021u},{0x4204D021u,0x4204D027u},{0x4204D021u,0x4204D111u},{0x4204D027u,0x4204D02Au},{0x4204D02Au,0x4204D030u},{0x4204D030u,0x4204D032u},{0x4204D030u,0x4204D039u},{0x4204D032u,0x4204D033u},{0x4204D033u,0x4204D038u},{0x4204D038u,0x4204D039u},{0x4204D039u,0x4204D03Cu},{0x4204D03Cu,0x4204D042u},{0x4204D042u,0x4204D044u},{0x4204D042u,0x4204D04Bu},{0x4204D044u,0x4204D045u},{0x4204D045u,0x4204D04Au},{0x4204D04Au,0x4204D04Bu},{0x4204D04Bu,0x4204D04Eu},{0x4204D04Eu,0x4204D054u},{0x4204D054u,0x4204D056u},{0x4204D054u,0x4204D05Du},{0x4204D056u,0x4204D057u},{0x4204D057u,0x4204D05Cu},{0x4204D05Cu,0x4204D05Du},{0x4204D05Du,0x4204D060u},{0x4204D060u,0x4204D066u},{0x4204D066u,0x4204D068u},{0x4204D066u,0x4204D06Fu},{0x4204D068u,0x4204D069u},{0x4204D069u,0x4204D06Eu},{0x4204D06Eu,0x4204D06Fu},{0x4204D06Fu,0x4204D072u},{0x4204D072u,0x4204D078u},{0x4204D078u,0x4204D07Au},{0x4204D078u,0x4204D081u},{0x4204D07Au,0x4204D07Bu},{0x4204D07Bu,0x4204D080u},{0x4204D080u,0x4204D081u},{0x4204D081u,0x4204D084u},{0x4204D084u,0x4204D08Au},{0x4204D08Au,0x4204D08Cu},{0x4204D08Au,0x4204D093u},{0x4204D08Cu,0x4204D08Du},{0x4204D08Du,0x4204D092u},{0x4204D092u,0x4204D093u},{0x4204D093u,0x4204D096u},{0x4204D096u,0x4204D09Cu},{0x4204D09Cu,0x4204D09Eu},{0x4204D09Cu,0x4204D0A5u},{0x4204D09Eu,0x4204D09Fu},{0x4204D09Fu,0x4204D0A4u},{0x4204D0A4u,0x4204D0A5u},{0x4204D0A5u,0x4204D0A8u},{0x4204D0A8u,0x4204D0AEu},{0x4204D0AEu,0x4204D0B0u},{0x4204D0AEu,0x4204D0B7u},{0x4204D0B0u,0x4204D0B1u},{0x4204D0B1u,0x4204D0B6u},{0x4204D0B6u,0x4204D0B7u},{0x4204D0B7u,0x4204D0BAu},{0x4204D0BAu,0x4204D0C0u},{0x4204D0C0u,0x4204D0C2u},{0x4204D0C0u,0x4204D0C9u},{0x4204D0C2u,0x4204D0C3u},{0x4204D0C3u,0x4204D0C8u},{0x4204D0C8u,0x4204D0C9u},{0x4204D0C9u,0x4204D0CCu},{0x4204D0CCu,0x4204D0D2u},{0x4204D0D2u,0x4204D0D4u},{0x4204D0D2u,0x4204D0DBu},{0x4204D0D4u,0x4204D0D5u},{0x4204D0D5u,0x4204D0DAu},{0x4204D0DAu,0x4204D0DBu},{0x4204D0DBu,0x4204D0DEu},{0x4204D0DEu,0x4204D0E4u},{0x4204D0E4u,0x4204D0E6u},{0x4204D0E4u,0x4204D0EDu},{0x4204D0E6u,0x4204D0E7u},{0x4204D0E7u,0x4204D0ECu},{0x4204D0ECu,0x4204D0EDu},{0x4204D0EDu,0x4204D0F0u},{0x4204D0F0u,0x4204D0F6u},{0x4204D0F6u,0x4204D0F8u},{0x4204D0F6u,0x4204D0FFu},{0x4204D0F8u,0x4204D0F9u},{0x4204D0F9u,0x4204D0FEu},{0x4204D0FEu,0x4204D0FFu},{0x4204D0FFu,0x4204D102u},{0x4204D102u,0x4204D108u},{0x4204D108u,0x4204D10Au},{0x4204D108u,0x4204D111u},{0x4204D10Au,0x4204D10Bu},{0x4204D10Bu,0x4204D110u},{0x4204D110u,0x4204D111u},{0x4204D111u,0x4204D112u},{0x4204D112u,0x4204D113u}};
 require(positive_rows==expected_rows&&positive_edges==expected_edges&&positive_edges.size()==101,"literal original88PC/101edge positive union");
 require(std::includes(positive_rows.begin(),positive_rows.end(),constructed_rows.begin(),constructed_rows.end())&&std::includes(positive_edges.begin(),positive_edges.end(),constructed_edges.begin(),constructed_edges.end()),"constructed subsets add zero original selections");
 auto row_file=[](const char* name,const std::set<U>& rows){std::ofstream out(name,std::ios::binary);require(bool(out),"row export opens");out<<std::hex<<std::uppercase;for(U pc:rows){out.width(8);out.fill('0');out<<pc<<'\n';}require(bool(out),"row export complete");};
 auto edge_file=[](const char* name,const std::set<std::pair<U,U>>& edges){std::ofstream out(name,std::ios::binary);require(bool(out),"edge export opens");out<<std::hex<<std::uppercase;for(auto [a,b]:edges){out.width(8);out.fill('0');out<<a<<"->";out.width(8);out<<b<<'\n';}require(bool(out),"edge export complete");};
 row_file("context-cleanup-d016-positive-rows.txt",positive_rows);edge_file("context-cleanup-d016-positive-edges.txt",positive_edges);row_file("context-cleanup-d016-constructed-rows.txt",constructed_rows);edge_file("context-cleanup-d016-constructed-edges.txt",constructed_edges);
 require(ordinary_anchors==20&&observer_anchors==20&&ordinary_cases==34&&observer_cases==34,"all108 fixed invocations actually completed");
}
void trace(U pc,CandidateNativeAbiState&,CandidateNativeFpState&,CandidateNativeConditionState&,const Call& actual){require(bool(observer_callback),"observer belongs to active isolated fixture invocation");observer_callback(pc,actual);}
} // namespace d016_fixture
int main(){using namespace d016_fixture;try{stage="twenty fixed positive profiles";positives();stage="five actual capture and alias constructions";callbacks();stage="twenty-four input, guard and lower profiles";rejected_inputs();stage="five exact two-byte publication failures";partial_writes();stage="four actual raw coverage exports";exports();std::cout<<"Context cleanup D016: "<<checks<<" checks passed; ordinary anchors "<<ordinary_anchors<<" / observer anchors "<<observer_anchors<<"; constructed ordinary "<<ordinary_cases<<" / observer "<<observer_cases<<"; positive rows "<<positive_rows.size()<<" / edges "<<positive_edges.size()<<"; native0\n";return 0;}catch(const std::exception& error){std::cerr<<"Context cleanup D016 "<<stage<<" after "<<checks<<": "<<error.what()<<'\n';return 1;}catch(...){std::cerr<<"Context cleanup D016 "<<stage<<" after "<<checks<<": unexpected fixture control exception\n";return 1;}}
