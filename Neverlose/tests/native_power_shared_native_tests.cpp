#include "fc/native_power_shared_native.hpp"
#include "native_double_sse_fixture.hpp"
#include "native_fmod_x87_fixture.hpp"
#include "native_pow_x87_fixture.hpp"
#include <algorithm>
#include <array>
#include <bit>
#include <functional>
#include <iostream>
#include <map>
#include <optional>
#include <set>
#include <stdexcept>
#include <vector>
#include <fstream>
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <bcrypt.h>

// Authored ordinary-entry fixture. Numeric backends execute only individual
// approved masked instructions. No original entry or whole power oracle runs.
namespace power_entry_test {
using U=std::uint32_t;using W=std::uint64_t;using R=fc::CandidateNativeRegister;
using F=fc::CandidateNativeFpField;using K=fc::CandidateNativeFpFieldKey;
using B=fc::CandidateNativeFpBytes;using I=fc::CandidateNativeFpInstruction;
using E=fc::CandidateNativeFpInstructionEffects;using Op=fc::CandidateNativeFpOpcode;
using View=fc::CandidateNativeFpReadView;using Entry=fc::CandidateNativePrimitiveEntry;
constexpr K cw{F::X87ControlWord,0},sw{F::X87StatusWord,0},tw{F::X87TagWord,0};
constexpr U All=0x8D5;std::size_t checks{};U image_saves{},image_restores{};const char* stage="start";
std::set<U> authored_rows,matched_rows,constructed_rows,prefix_rows;
constexpr std::array<U,880> source_sites{
 0x42032780u,0x42032787u,0x4203278Du,0x42032790u,0x42032795u,0x42032799u,0x4203279Eu,0x420327A3u,
 0x420327A5u,0x420327A8u,0x420327ACu,0x420327B0u,0x420327B4u,0x420327B8u,0x420327BEu,0x42046164u,
 0x42046168u,0x4204616Du,0x4204616Fu,0x42046170u,0x42046171u,0x42046174u,0x4204617Au,0x4204617Cu,
 0x42046181u,0x42046187u,0x4204618Bu,0x42046191u,0x42046197u,0x4204619Cu,0x420461A2u,0x420461A7u,
 0x420461ADu,0x420461B1u,0x420461B4u,0x420461BAu,0x420461BCu,0x420461C1u,0x420461C4u,0x420461C6u,
 0x420461C8u,0x420461CFu,0x420461D5u,0x420461DBu,0x420461E0u,0x420461E5u,0x420461ECu,0x420461F2u,
 0x420461F8u,0x420461FDu,0x42046202u,0x42046203u,0x42046204u,0x42046208u,0x4204620Du,0x4204620Fu,
 0x42046211u,0x42046213u,0x42046215u,0x42046216u,0x42046218u,0x4204621Au,0x4204621Cu,0x4204621Du,
 0x4204621Fu,0x42046220u,0x42046221u,0x42046223u,0x42046225u,0x42046227u,0x42046229u,0x4204622Au,
 0x4204622Bu,0x4204622Du,0x4204622Eu,0x4204622Fu,0x42046231u,0x42046233u,0x42046235u,0x4204623Au,
 0x4204623Eu,0x42046240u,0x42046244u,0x42046249u,0x4204624Du,0x4204624Fu,0x42046254u,0x4204625Au,
 0x4204625Fu,0x42046261u,0x42046265u,0x42046267u,0x42046269u,0x4204626Bu,0x4204626Eu,0x42046270u,
 0x42046271u,0x42046274u,0x42046277u,0x4204627Bu,0x4204627Cu,0x4204627Fu,0x42046284u,0x42046287u,
 0x42046288u,0x4204628Bu,0x4204628Du,0x42046290u,0x42046292u,0x42046298u,0x4204629Du,0x420462A2u,
 0x420462A6u,0x420462ABu,0x420462AFu,0x420462B5u,0x420462B7u,0x420462BBu,0x420462C0u,0x420462C4u,
 0x420462C6u,0x420462CBu,0x420462CFu,0x420462D2u,0x420462DAu,0x420462DCu,0x420462E2u,0x420462E4u,
 0x420462E6u,0x420462E8u,0x420462EDu,0x420462F2u,0x420462F4u,0x420462F6u,0x420462FCu,0x420462FEu,
 0x42046303u,0x42046305u,0x42046307u,0x4204630Cu,0x4204630Eu,0x42046313u,0x42046315u,0x42046317u,
 0x4204631Du,0x4204631Fu,0x42046321u,0x42046327u,0x4204632Cu,0x42046331u,0x42046333u,0x42046335u,
 0x42046337u,0x42046339u,0x4204633Au,0x4204633Cu,0x4204633Du,0x4204633Fu,0x42046345u,0x42046347u,
 0x42046349u,0x4204634Bu,0x4204634Du,0x4204634Eu,0x42046350u,0x42046351u,0x42046353u,0x42046355u,
 0x42046356u,0x42046358u,0x4204A629u,0x4204A62Fu,0x4204A637u,0x4204A63Fu,0x4204A643u,0x4204A647u,
 0x4204A64Cu,0x4204A651u,0x4204A655u,0x4204A65Au,0x4204A65Fu,0x4204A662u,0x4204A667u,0x4204A670u,
 0x4204A679u,0x4204A67Bu,0x4204A684u,0x4204A689u,0x4204A68Bu,0x4204A68Eu,0x4204A690u,0x4204A696u,
 0x4204A69Cu,0x4204A6A1u,0x4204A6A6u,0x4204A6AAu,0x4204A6AEu,0x4204A6B3u,0x4204A6B7u,0x4204A6BFu,
 0x4204A6C3u,0x4204A6C8u,0x4204A6CDu,0x4204A6D5u,0x4204A6DAu,0x4204A6DDu,0x4204A6E2u,0x4204A6EBu,
 0x4204A6F4u,0x4204A6F6u,0x4204A6FFu,0x4204A707u,0x4204A70Bu,0x4204A70Fu,0x4204A713u,0x4204A718u,
 0x4204A71Du,0x4204A725u,0x4204A729u,0x4204A731u,0x4204A736u,0x4204A739u,0x4204A73Eu,0x4204A747u,
 0x4204A750u,0x4204A759u,0x4204A75Du,0x4204A761u,0x4204A765u,0x4204A769u,0x4204A76Du,0x4204A771u,
 0x4204A775u,0x4204A779u,0x4204A77Du,0x4204A781u,0x4204A785u,0x4204A789u,0x4204A78Fu,0x4204A794u,
 0x4204A798u,0x4204A79Cu,0x4204A7A4u,0x4204A7A9u,0x4204A7ADu,0x4204A7B1u,0x4204A7B5u,0x4204A7B9u,
 0x4204A7BDu,0x4204A7C1u,0x4204A7C6u,0x4204A7CBu,0x4204A7D1u,0x4204A7D7u,0x4204A7DCu,0x4204A7DEu,
 0x4204A7E3u,0x4204A7E5u,0x4204A7EAu,0x4204A7ECu,0x4204A7F2u,0x4204A7F8u,0x4204A7FCu,0x4204A800u,
 0x4204A808u,0x4204A80Cu,0x4204A810u,0x4204A814u,0x4204A818u,0x4204A81Du,0x4204A822u,0x4204A826u,
 0x4204A82Au,0x4204A82Eu,0x4204A832u,0x4204A836u,0x4204A83Au,0x4204A842u,0x4204A846u,0x4204A84Au,
 0x4204A84Eu,0x4204A856u,0x4204A85Au,0x4204A85Fu,0x4204A863u,0x4204A868u,0x4204A86Au,0x4204A86Fu,
 0x4204A871u,0x4204A876u,0x4204A879u,0x4204A87Fu,0x4204A881u,0x4204A884u,0x4204A887u,0x4204A88Du,
 0x4204A891u,0x4204A895u,0x4204A89Du,0x4204A8A1u,0x4204A8A9u,0x4204A8ADu,0x4204A8B1u,0x4204A8B3u,
 0x4204A8B5u,0x4204A8B7u,0x4204A8B9u,0x4204A8C1u,0x4204A8C9u,0x4204A8CDu,0x4204A8D1u,0x4204A8D6u,
 0x4204A8DAu,0x4204A8DEu,0x4204A8E3u,0x4204A8E7u,0x4204A8ECu,0x4204A8F0u,0x4204A8F8u,0x4204A8FCu,
 0x4204A902u,0x4204A906u,0x4204A90Bu,0x4204A910u,0x4204A918u,0x4204A91Cu,0x4204A920u,0x4204A924u,
 0x4204A928u,0x4204A92Cu,0x4204A930u,0x4204A934u,0x4204A938u,0x4204A93Cu,0x4204A940u,0x4204A945u,
 0x4204A949u,0x4204A94Eu,0x4204A952u,0x4204A956u,0x4204A95Au,0x4204A95Du,0x4204A961u,0x4204A965u,
 0x4204A969u,0x4204A96Fu,0x4204A973u,0x4204A976u,0x4204A977u,0x4204A97Du,0x4204A985u,0x4204A989u,
 0x4204A98Du,0x4204A991u,0x4204A996u,0x4204A99Au,0x4204A9A0u,0x4204A9A6u,0x4204A9A8u,0x4204A9ABu,
 0x4204A9B1u,0x4204A9B4u,0x4204A9BAu,0x4204A9BCu,0x4204A9C2u,0x4204A9C7u,0x4204A9CBu,0x4204A9D0u,
 0x4204A9D4u,0x4204A9D9u,0x4204A9DDu,0x4204A9E1u,0x4204A9E5u,0x4204A9E9u,0x4204A9EDu,0x4204A9F1u,
 0x4204A9F3u,0x4204A9F9u,0x4204A9FFu,0x4204AA05u,0x4204AA0Au,0x4204AA0Fu,0x4204AA15u,0x4204AA1Bu,
 0x4204AA21u,0x4204AA26u,0x4204AA2Au,0x4204AA32u,0x4204AA37u,0x4204AA3Bu,0x4204AA43u,0x4204AA47u,
 0x4204AA4Bu,0x4204AA4Fu,0x4204AA54u,0x4204AA59u,0x4204AA5Bu,0x4204AA61u,0x4204AA64u,0x4204AA66u,
 0x4204AA6Bu,0x4204AA73u,0x4204AA7Bu,0x4204AA80u,0x4204AA86u,0x4204AA8Cu,0x4204AA90u,0x4204AA95u,
 0x4204AA99u,0x4204AA9Bu,0x4204AAA0u,0x4204AAA5u,0x4204AAABu,0x4204AAB1u,0x4204AAB4u,0x4204AABAu,
 0x4204AABFu,0x4204AAC4u,0x4204AAC8u,0x4204AACDu,0x4204AAD2u,0x4204AADAu,0x4204AAE2u,0x4204AAE6u,
 0x4204AAEAu,0x4204AAEFu,0x4204AAF3u,0x4204AAF6u,0x4204AAF8u,0x4204AAFCu,0x4204AB00u,0x4204AB08u,
 0x4204AB0Du,0x4204AB12u,0x4204AB16u,0x4204AB1Bu,0x4204AB1Eu,0x4204AB23u,0x4204AB2Cu,0x4204AB35u,
 0x4204AB37u,0x4204AB40u,0x4204AB45u,0x4204AB4Au,0x4204AB4Cu,0x4204AB52u,0x4204AB55u,0x4204AB57u,
 0x4204AB5Bu,0x4204AB61u,0x4204AB64u,0x4204AB66u,0x4204AB69u,0x4204AB6Bu,0x4204AB70u,0x4204AB72u,
 0x4204AB76u,0x4204AB7Bu,0x4204AB83u,0x4204AB89u,0x4204AB8Du,0x4204AB92u,0x4204AB97u,0x4204AB9Au,
 0x4204AB9Cu,0x4204AB9Fu,0x4204ABA5u,0x4204ABA7u,0x4204ABA8u,0x4204ABB0u,0x4204ABB4u,0x4204ABB8u,
 0x4204ABBCu,0x4204ABC0u,0x4204ABC6u,0x4204ABCCu,0x4204ABD2u,0x4204ABD7u,0x4204ABDDu,0x4204ABE0u,
 0x4204ABE6u,0x4204ABEBu,0x4204ABF0u,0x4204ABF2u,0x4204ABF8u,0x4204ABFEu,0x4204AC03u,0x4204AC07u,
 0x4204AC0Fu,0x4204AC14u,0x4204AC18u,0x4204AC1Cu,0x4204AC20u,0x4204AC24u,0x4204AC28u,0x4204AC2Du,
 0x4204AC32u,0x4204AC34u,0x4204AC3Au,0x4204AC3Fu,0x4204AC44u,0x4204AC47u,0x4204AC49u,0x4204AC4Fu,
 0x4204AC50u,0x4204AC56u,0x4204AC57u,0x4204AC5Du,0x4204AC62u,0x4204AC67u,0x4204AC6Au,0x4204AC70u,
 0x4204AC72u,0x4204AC73u,0x4204AC79u,0x4204AC7Eu,0x4204AC83u,0x4204AC86u,0x4204AC8Cu,0x4204AC8Eu,
 0x4204AC8Fu,0x4204AC93u,0x4204AC97u,0x4204AC9Cu,0x4204ACA1u,0x4204ACA7u,0x4204ACABu,0x4204ACB0u,
 0x4204ACB4u,0x4204ACBAu,0x4204ACBCu,0x4204ACC1u,0x4204ACC4u,0x4204ACCAu,0x4204ACD2u,0x4204ACDAu,
 0x4204ACDEu,0x4204ACE3u,0x4204ACE8u,0x4204ACEEu,0x4204ACF4u,0x4204ACF8u,0x4204ACFBu,0x4204ACFDu,
 0x4204AD02u,0x4204AD06u,0x4204AD0Cu,0x4204AD12u,0x4204AD18u,0x4204AD1Au,0x4204AD1Cu,0x4204AD1Du,
 0x4204AD25u,0x4204AD29u,0x4204AD2Du,0x4204AD31u,0x4204AD35u,0x4204AD3Au,0x4204AD3Fu,0x4204AD41u,
 0x4204AD46u,0x4204AD4Cu,0x4204AD51u,0x4204AD57u,0x4204AD59u,0x4204AD5Cu,0x4204AD62u,0x4204AD65u,
 0x4204AD67u,0x4204AD6Cu,0x4204AD71u,0x4204AD76u,0x4204AD78u,0x4204AD7Au,0x4204AD7Bu,0x4204AD80u,
 0x4204AD85u,0x4204AD8Au,0x4204AD8Cu,0x4204AD8Eu,0x4204AD8Fu,0x4204AD95u,0x4204AD96u,0x4204AD9Au,
 0x4204AD9Eu,0x4204ADA3u,0x4204ADA5u,0x4204ADA9u,0x4204ADAEu,0x4204ADB2u,0x4204ADB8u,0x4204ADBAu,
 0x4204ADBCu,0x4204ADC4u,0x4204ADC9u,0x4204ADCCu,0x4204ADCEu,0x4204ADD2u,0x4204ADD7u,0x4204ADDCu,
 0x4204ADE1u,0x4204ADE3u,0x4204ADE5u,0x4204ADE8u,0x4204ADEAu,0x4204ADEDu,0x4204ADF3u,0x4204ADF7u,
 0x4204ADFAu,0x4204ADFBu,0x4204ADFDu,0x4204ADFEu,0x4204AE01u,0x4204AE07u,0x4204AE0Bu,0x4204AE0Du,
 0x4204AE10u,0x4204AE14u,0x4204AE17u,0x4204AE1Bu,0x4204AE1Eu,0x4204AE21u,0x4204AE26u,0x4204AE2Au,
 0x4204AE2Du,0x4204AE2Eu,0x4204AE31u,0x4204AE33u,0x4204AE38u,0x4204AE3Eu,0x4204AE3Fu,0x4204AE41u,
 0x4204AE44u,0x4204AE4Au,0x4204AE50u,0x4204AE53u,0x4204AE54u,0x4204AE59u,0x4204AE5Bu,0x4204AE60u,
 0x4204AE66u,0x4204AE67u,0x4204AE69u,0x4204AE6Cu,0x4204AE72u,0x4204AE75u,0x4204AE7Bu,0x4204AE7Cu,
 0x4204AE81u,0x4204AE85u,0x4204AE89u,0x4204AE91u,0x4204AE93u,0x4204AE99u,0x4204AE9Du,0x4204AEA5u,
 0x4204AEA9u,0x4204AEADu,0x4204AEAFu,0x4204AEB1u,0x4204AEB3u,0x4204AEB5u,0x4204AEBDu,0x4204AEC5u,
 0x4204AEC9u,0x4204AECDu,0x4204AED2u,0x4204AED6u,0x4204AEDAu,0x4204AEDEu,0x4204AEE6u,0x4204AEEAu,
 0x4204AEF0u,0x4204AEF2u,0x4204AEF5u,0x4204AEF8u,0x4204AEFAu,0x4204AEFDu,0x4204AEFFu,0x4204AF03u,
 0x4204AF08u,0x4204AF0Du,0x4204AF13u,0x4204AF17u,0x4204AF1Cu,0x4204AF21u,0x4204AF29u,0x4204AF2Du,
 0x4204AF31u,0x4204AF35u,0x4204AF39u,0x4204AF3Du,0x4204AF41u,0x4204AF45u,0x4204AF49u,0x4204AF4Du,
 0x4204AF51u,0x4204AF56u,0x4204AF5Au,0x4204AF5Fu,0x4204AF63u,0x4204AF67u,0x4204AF6Bu,0x4204AF70u,
 0x4204AF74u,0x4204AF78u,0x4204AF7Cu,0x4204AF80u,0x4204AF84u,0x4204AF88u,0x4204AF8Cu,0x4204AF90u,
 0x4204AF94u,0x4204AF98u,0x4204AF9Cu,0x4204AFA0u,0x4204AFA4u,0x4204AFA8u,0x4204AFADu,0x4204AFAEu,
 0x4204AFB2u,0x4204AFB6u,0x4204AFBAu,0x4204AFBDu,0x4204AFBFu,0x4204AFC0u,0x4204AFC4u,0x4204AFC8u,
 0x4204AFCCu,0x4204AFD0u,0x4204AFD4u,0x4204AFD9u,0x4204AFDEu,0x4204AFE3u,0x4204AFE8u,0x4204AFEEu,
 0x4204AFF3u,0x4204AFF6u,0x4204AFFCu,0x4204AFFFu,0x4204B005u,0x4204B009u,0x4204B00Cu,0x4204B00Du,
 0x4204B00Eu,0x4204B012u,0x4204B016u,0x4204B01Au,0x4204B01Eu,0x4204B023u,0x4204B028u,0x4204B02Du,
 0x4204B032u,0x4204B038u,0x4204B03Du,0x4204B040u,0x4204B046u,0x4204B049u,0x4204B04Fu,0x4204B053u,
 0x4204B056u,0x4204B057u,0x4204B05Fu,0x4204B063u,0x4204B067u,0x4204B06Cu,0x4204B070u,0x4204B075u,
 0x4204B07Au,0x4204B07Fu,0x4204B082u,0x4204B084u,0x4204B08Cu,0x4204B094u,0x4204B099u,0x4204B0A1u,
 0x4204B0A5u,0x4204B0AAu,0x4204B0AFu,0x4204B0B3u,0x4204B0B8u,0x4204B0BDu,0x4204B0C2u,0x4204B0C4u,
 0x4204B0C9u,0x4204B0CBu,0x4204B0D1u,0x4204B0D7u,0x4204B0DCu,0x4204B0DEu,0x4204B0E4u,0x4204B0E8u,
 0x4204B0EDu,0x4204B0F0u,0x4204B0F6u,0x4204B0FAu,0x4204B0FDu,0x4204B0FEu,0x4204B104u,0x4204B109u,
 0x4204B10Fu,0x4204B115u,0x4204B11Au,0x4204B11Cu,0x4204B121u,0x4204B124u,0x4204B12Au,0x42050970u,
 0x42050972u,0x42050974u,0x42050976u,0x42050978u,0x4205097Au,0x4205097Cu,0x4205097Eu,0x42050980u,
 0x42050982u,0x42050984u,0x42050A0Eu,0x42050A14u,0x42050A16u,0x42050A19u,0x42050A1Au,0x42050A59u,
 0x42050A5Cu,0x42050A5Fu,0x42050A63u,0x42050A66u,0x42050A6Bu,0x42050A6Du,0x42050A72u,0x42050A74u,
 0x42050A78u,0x42050A7Cu,0x42050A7Eu,0x42050A82u,0x42050A84u,0x42050A85u,0x42050A87u,0x42050A8Bu,
 0x42050A8Du,0x42050A92u,0x42050A95u,0x42050A97u,0x42050A9Cu,0x42050A9Du,0x42050A9Eu,0x42050AA3u,
 0x42050AA4u,0x42050AA5u,0x42050AA8u,0x42050AA9u,0x42050AAAu,0x42050AB0u,0x42050AB2u,0x42050AB4u,
 0x42050AB6u,0x42050AB8u,0x42050ABAu,0x42050AC0u,0x42050AC1u,0x42050AC3u,0x42050AC4u,0x42050AC9u,
 0x42050ACBu,0x42050AD1u,0x42050AD3u,0x42050AD9u,0x42050ADBu,0x42050ADDu,0x42050ADFu,0x42050AE1u,
 0x42050AE3u,0x42050AE9u,0x42050AEAu,0x42050AECu,0x42050AEDu,0x42050AF2u,0x42050AF4u,0x42050AFAu,
};
constexpr std::array<U,13> source_calls{
 0x42046168u,0x4204617Cu,0x42046197u,0x420461BCu,0x420461FDu,0x42046208u,0x42046244u,0x4204627Fu,
 0x420462C6u,0x4204630Eu,0x4204AE21u,0x42050A97u,0x42050A9Eu,
};
constexpr std::array<U,26> source_returns{
 0x42046203u,0x4204622Au,0x4204622Eu,0x42046355u,0x42046358u,0x4204A976u,0x4204ABA7u,0x4204AC4Fu,
 0x4204AC56u,0x4204AC72u,0x4204AC8Eu,0x4204AD1Cu,0x4204AD7Au,0x4204AD8Eu,0x4204AD95u,0x4204ADFAu,
 0x4204ADFDu,0x4204AE2Du,0x4204B00Cu,0x4204B056u,0x4204B0FDu,0x42050984u,0x42050A1Au,0x42050A9Du,
 0x42050AA4u,0x42050AA9u,
};
struct Route{W x,y;bool matched,sse;U control,mxcsr,report_mode;};
std::map<U,Route> successful_routes,successful_origin_routes;
struct AccessRoute{Route route;U count;};std::map<U,AccessRoute> successful_reads,successful_stores;
std::set<U> ordinary_calls,ordinary_returns,constructed_calls,constructed_returns;
std::function<void(U,fc::CandidateNativeAbiState&,fc::CandidateNativeFpState&,fc::CandidateNativeConditionState&)> active;
void trace(U pc,auto& cpu,auto& fp,auto& flags){if(active)active(pc,cpu,fp,flags);}
void check(bool value,const char* why){++checks;if(!value)throw std::runtime_error(why);}
template<class Fn>void rejected(Fn fn,const char* why){bool hit=false;try{fn();}catch(const fc::UnsupportedCandidateNativeAbiPath&){hit=true;}check(hit,why);}
B bits(W v,U n){B b{};b.size=std::uint8_t(n);for(U k=0;k<n;++k)b.bytes[k]=std::uint8_t(v>>(k*8));return b;}
W number(const B& b){W v=0;for(U k=0;k<b.size&&k<8;++k)v|=W(b.bytes[k])<<(k*8);return v;}
std::span<const std::uint8_t> span(const B& b){return {b.bytes.data(),b.size};}
bool same(const B& x,const B& y){return x.size==y.size&&std::equal(x.bytes.begin(),x.bytes.begin()+x.size,y.bytes.begin());}
B raw_binary64(W value){
 const U exponent=U(value>>52)&0x7FF;W fraction=value&0xFFFFFFFFFFFFFULL;U extended=0;
 if(exponent==0x7FF){extended=0x7FFF;fraction=0x8000000000000000ULL|(fraction<<11);}
 else if(exponent){extended=exponent+15360;fraction=0x8000000000000000ULL|(fraction<<11);}
 else if(fraction){const U n=U(std::bit_width(fraction));extended=15308+n;fraction<<=64-n;}
 B b=bits(fraction,8);b.size=10;extended|=U(value>>48)&0x8000;b.bytes[8]=std::uint8_t(extended);b.bytes[9]=std::uint8_t(extended>>8);return b;
}
W exact_power_two(int exponent,bool negative=false){
 const W sign=negative?0x8000000000000000ULL:0;
 if(exponent>1023)return sign|0x7FF0000000000000ULL;
 if(exponent< -1074)return sign;
 return sign|(exponent>= -1022?W(exponent+1023)<<52:W(1)<<(exponent+1074));
}
const std::array<K,25>& keys(){static const auto value=[] {std::array<K,25> a{};U n=0;for(F f:{F::X87ControlWord,F::X87StatusWord,F::X87TagWord})a[n++]={f,0};for(U k=0;k<8;++k)a[n++]={F::X87PhysicalRegister,std::uint8_t(k)};for(U k=0;k<8;++k)a[n++]={F::XmmRegister,std::uint8_t(k)};a[n++]={F::Mxcsr,0};for(F f:{F::X87Opcode,F::X87InstructionPointer,F::X87InstructionSelector,F::X87DataPointer,F::X87DataSelector})a[n++]={f,0};return a;}();return value;}
U key_index(K k){const auto p=std::find(keys().begin(),keys().end(),k);if(p==keys().end())throw std::runtime_error("field key");return U(p-keys().begin());}
U width(K k){return k.field==F::X87PhysicalRegister?10u:k.field==F::XmmRegister?16u:k.field==F::Mxcsr||k.field==F::X87InstructionPointer||k.field==F::X87DataPointer?4u:2u;}
struct OriginRecord{U site,fop;int base;U displacement,input,output;};
constexpr std::array<OriginRecord,144> origin_records{{
    {0x420461BAu,0x1F1u,-2,0x00000000u,0,0},
    {0x420461C6u,0x1E0u,-2,0x00000000u,0,0},
    {0x4204620Du,0x1E8u,-2,0x00000000u,0,0},
    {0x4204620Fu,0x7E9u,-2,0x00000000u,0,0},
    {0x42046218u,0x1C9u,-2,0x00000000u,0,0},
    {0x4204621Au,0x1E5u,-2,0x00000000u,0,0},
    {0x42046223u,0x5D8u,-2,0x00000000u,0,0},
    {0x42046225u,0x5D8u,-2,0x00000000u,0,0},
    {0x42046227u,0x1E8u,-2,0x00000000u,0,0},
    {0x4204622Bu,0x6C1u,-2,0x00000000u,0,0},
    {0x42046274u,0x51Cu,4,0x00000000u,0,8},
    {0x42046277u,0x55Cu,4,0x00000008u,0,8},
    {0x4204628Bu,0x501u,6,0x00000000u,8,0},
    {0x420462B5u,0x5D8u,-2,0x00000000u,0,0},
    {0x420462DCu,0x32Du,-1,0x4216C010u,10,0},
    {0x420462E6u,0x1E0u,-2,0x00000000u,0,0},
    {0x420462F2u,0x1EEu,-2,0x00000000u,0,0},
    {0x420462FCu,0x1E0u,-2,0x00000000u,0,0},
    {0x42046303u,0x5D8u,-2,0x00000000u,0,0},
    {0x42046305u,0x1E8u,-2,0x00000000u,0,0},
    {0x4204630Cu,0x1C1u,-2,0x00000000u,0,0},
    {0x42046313u,0x1E0u,-2,0x00000000u,0,0},
    {0x4204631Du,0x5D8u,-2,0x00000000u,0,0},
    {0x4204631Fu,0x5D8u,-2,0x00000000u,0,0},
    {0x42046321u,0x32Du,-1,0x4216BF80u,10,0},
    {0x42046331u,0x1C0u,-2,0x00000000u,0,0},
    {0x42046333u,0x1FCu,-2,0x00000000u,0,0},
    {0x42046335u,0x0D9u,-2,0x00000000u,0,0},
    {0x4204633Fu,0x40Du,-1,0x42166984u,8,0},
    {0x42046347u,0x1C0u,-2,0x00000000u,0,0},
    {0x42046349u,0x1FCu,-2,0x00000000u,0,0},
    {0x4204634Bu,0x6D9u,-2,0x00000000u,0,0},
    {0x42046356u,0x5D8u,-2,0x00000000u,0,0},
    {0x42049F69u,0x545u,3,0x00000008u,8,0},
    {0x42049F6Eu,0x51Cu,4,0x00000000u,0,8},
    {0x42049FC8u,0x545u,3,0x00000008u,8,0},
    {0x42049FCBu,0x1EEu,-2,0x00000000u,0,0},
    {0x42049FCDu,0x2E9u,-2,0x00000000u,0,0},
    {0x4204A96Fu,0x544u,4,0x00000004u,8,0},
    {0x4204ABA5u,0x1EEu,-2,0x00000000u,0,0},
    {0x4204AC49u,0x505u,-1,0x4216AB10u,8,0},
    {0x4204AC50u,0x505u,-1,0x4216AB08u,8,0},
    {0x4204AC70u,0x1EEu,-2,0x00000000u,0,0},
    {0x4204AC8Cu,0x1EEu,-2,0x00000000u,0,0},
    {0x4204AD1Au,0x1E8u,-2,0x00000000u,0,0},
    {0x4204AD78u,0x1EEu,-2,0x00000000u,0,0},
    {0x4204AD8Cu,0x1EEu,-2,0x00000000u,0,0},
    {0x4204AD8Fu,0x505u,-1,0x4216AB00u,8,0},
    {0x4204ADF3u,0x544u,4,0x00000004u,8,0},
    {0x4204ADFBu,0x1E8u,-2,0x00000000u,0,0},
    {0x4204AE26u,0x544u,4,0x00000010u,8,0},
    {0x4204B005u,0x544u,4,0x00000004u,8,0},
    {0x4204B04Fu,0x544u,4,0x00000004u,8,0},
    {0x4204B0F6u,0x544u,4,0x00000004u,8,0},
    {0x42050930u,0x55Du,3,0xFFFFFFF8u,0,8},
    {0x42050953u,0x545u,3,0xFFFFFFF8u,8,0},
    {0x42050970u,0x1C0u,-2,0x00000000u,0,0},
    {0x42050972u,0x1FCu,-2,0x00000000u,0,0},
    {0x42050974u,0x4E1u,-2,0x00000000u,0,0},
    {0x42050976u,0x1C9u,-2,0x00000000u,0,0},
    {0x42050978u,0x1E0u,-2,0x00000000u,0,0},
    {0x4205097Au,0x1F0u,-2,0x00000000u,0,0},
    {0x4205097Cu,0x1E8u,-2,0x00000000u,0,0},
    {0x4205097Eu,0x6C1u,-2,0x00000000u,0,0},
    {0x42050980u,0x1FDu,-2,0x00000000u,0,0},
    {0x42050982u,0x5D9u,-2,0x00000000u,0,0},
    {0x420509C4u,0x502u,7,0x00000000u,8,0},
    {0x420509E9u,0x32Cu,4,0x00000000u,10,0},
    {0x42050A5Cu,0x514u,4,0x00000000u,0,8},
    {0x42050AAAu,0x505u,-1,0x4216BFECu,8,0},
    {0x42050AB0u,0x1C9u,-2,0x00000000u,0,0},
    {0x42050AB2u,0x1FDu,-2,0x00000000u,0,0},
    {0x42050AB4u,0x5D9u,-2,0x00000000u,0,0},
    {0x42050AB6u,0x1C0u,-2,0x00000000u,0,0},
    {0x42050AB8u,0x1E1u,-2,0x00000000u,0,0},
    {0x42050ABAu,0x41Du,-1,0x4216BFDCu,8,0},
    {0x42050ACBu,0x40Du,-1,0x4216BFFCu,8,0},
    {0x42050AD3u,0x505u,-1,0x4216BFE4u,8,0},
    {0x42050AD9u,0x1C9u,-2,0x00000000u,0,0},
    {0x42050ADBu,0x1FDu,-2,0x00000000u,0,0},
    {0x42050ADDu,0x5D9u,-2,0x00000000u,0,0},
    {0x42050ADFu,0x1C0u,-2,0x00000000u,0,0},
    {0x42050AE1u,0x1E1u,-2,0x00000000u,0,0},
    {0x42050AE3u,0x41Du,-1,0x4216BFD4u,8,0},
    {0x42050AF4u,0x40Du,-1,0x4216BFF4u,8,0},
    {0x42050E4Du,0x545u,3,0x00000008u,8,0},
    {0x42050E52u,0x51Cu,4,0x00000000u,0,8},
    {0x42050E60u,0x545u,3,0x00000008u,8,0},
    {0x42050E65u,0x51Cu,4,0x00000000u,0,8},
    {0x42050E6Du,0x545u,3,0x00000008u,8,0},
    {0x42050E70u,0x5E1u,-2,0x00000000u,0,0},
    {0x42050E76u,0x5D9u,-2,0x00000000u,0,0},
    {0x42050E7Du,0x40Du,-1,0x420FD0B0u,8,0},
    {0x42050E85u,0x555u,3,0xFFFFFFF8u,0,8},
    {0x42050E88u,0x51Cu,4,0x00000000u,0,8},
    {0x42050E90u,0x545u,3,0xFFFFFFF8u,8,0},
    {0x42050E93u,0x2E9u,-2,0x00000000u,0,0},
    {0x42050EA8u,0x5D8u,-2,0x00000000u,0,0},
    {0x42050EB3u,0x545u,3,0x00000008u,8,0},
    {0x42050EBBu,0x1E1u,-2,0x00000000u,0,0},
    {0x42050ECDu,0x1E8u,-2,0x00000000u,0,0},
    {0x42050ECFu,0x0D1u,-2,0x00000000u,0,0},
    {0x42050ED8u,0x5D9u,-2,0x00000000u,0,0},
    {0x42050EDAu,0x5D8u,-2,0x00000000u,0,0},
    {0x42050EDCu,0x505u,-1,0x42166050u,8,0},
    {0x42050EE7u,0x0D1u,-2,0x00000000u,0,0},
    {0x42050EEBu,0x5D9u,-2,0x00000000u,0,0},
    {0x42050EF9u,0x5D8u,-2,0x00000000u,0,0},
    {0x42050EFBu,0x1EEu,-2,0x00000000u,0,0},
    {0x42050F0Du,0x1E8u,-2,0x00000000u,0,0},
    {0x42050F0Fu,0x0D1u,-2,0x00000000u,0,0},
    {0x42050F18u,0x5D9u,-2,0x00000000u,0,0},
    {0x42050F1Au,0x5D8u,-2,0x00000000u,0,0},
    {0x42050F1Cu,0x1EEu,-2,0x00000000u,0,0},
    {0x42050F23u,0x0D1u,-2,0x00000000u,0,0},
    {0x42050F27u,0x5D9u,-2,0x00000000u,0,0},
    {0x42050F35u,0x5D8u,-2,0x00000000u,0,0},
    {0x42050F37u,0x505u,-1,0x42166050u,8,0},
    {0x42050F42u,0x5D8u,-2,0x00000000u,0,0},
    {0x42050F53u,0x1EEu,-2,0x00000000u,0,0},
    {0x42050F55u,0x545u,3,0x00000010u,8,0},
    {0x42050F58u,0x0D1u,-2,0x00000000u,0,0},
    {0x42050F65u,0x0D9u,-2,0x00000000u,0,0},
    {0x42050F71u,0x5D8u,-2,0x00000000u,0,0},
    {0x42050F73u,0x1E8u,-2,0x00000000u,0,0},
    {0x42050F82u,0x545u,3,0x00000010u,8,0},
    {0x42050F87u,0x51Cu,4,0x00000000u,0,8},
    {0x42050F8Fu,0x1EEu,-2,0x00000000u,0,0},
    {0x42050F91u,0x545u,3,0x00000010u,8,0},
    {0x42050F96u,0x0D1u,-2,0x00000000u,0,0},
    {0x42050FA1u,0x5D9u,-2,0x00000000u,0,0},
    {0x42050FA3u,0x5D8u,-2,0x00000000u,0,0},
    {0x42050FA5u,0x505u,-1,0x42166050u,8,0},
    {0x42050FB0u,0x1E0u,-2,0x00000000u,0,0},
    {0x42050FB4u,0x0D9u,-2,0x00000000u,0,0},
    {0x42050FC2u,0x5D8u,-2,0x00000000u,0,0},
    {0x42050FC4u,0x505u,-1,0x42166060u,8,0},
    {0x42050FCCu,0x5D8u,-2,0x00000000u,0,0},
    {0x42050FCEu,0x1E8u,-2,0x00000000u,0,0},
    {0x42050FD3u,0x518u,5,0x00000000u,0,8},
    {0x4205153Au,0x545u,3,0x00000008u,8,0},
    {0x4205153Du,0x1FCu,-2,0x00000000u,0,0},
    {0x4205153Fu,0x55Du,3,0xFFFFFFF8u,0,8},
    {0x42051542u,0x545u,3,0xFFFFFFF8u,8,0},
}};
struct Origins final:fc::NativePowerSharedNativeOrigins{
 mutable std::vector<U> queries;std::optional<U> missing;bool mapped=true;std::function<void(U)> observe;
 fc::CandidateNativeFpInstructionOrigin value(U pc)const{fc::CandidateNativeFpInstructionOrigin o{};if(!mapped)return o;const auto p=std::find_if(origin_records.begin(),origin_records.end(),[&](auto r){return r.site==pc;});if(p==origin_records.end())throw std::runtime_error("unknown computational site");o.evidence_instruction=0xBAD00000;o.memory_token=0xBAD00004;o.virtual_instruction=0x79000000+(pc&0xFFFF)*4;o.code_selector=std::uint16_t{0x33};if(p->base!=-2)o.data_selector=std::uint16_t(p->base==3||p->base==4?0x53:0x2B);o.x87_opcode=std::uint16_t(p->fop);return o;}
 fc::CandidateNativeFpInstructionOrigin origin_for_x87_instruction(U pc)const override{queries.push_back(pc);if(observe)observe(pc);if(missing==pc)throw fc::UnsupportedCandidateNativeAbiPath("missing reached power origin");return value(pc);}
};
struct Event{U site,address,count;bool write;std::vector<std::uint8_t> bytes;};
struct Memory final:fc::CandidateStorageEffects{
 const std::map<U,std::uint8_t>* constant_cells=nullptr;std::map<U,std::uint8_t> cells;std::vector<std::uint8_t> buffer;std::vector<Event> events;U site{},prefix{};std::optional<U> fail_site,short_site,short_size;std::function<void(U,U)> before_read;std::function<void(U,std::span<const std::uint8_t>)> before_write;
 void put(U p,W value,U n=4){const auto b=bits(value,n);for(U k=0;k<n;++k)cells[p+k]=b.bytes[k];}
 void raw(U p,std::span<const std::uint8_t> b){for(U k=0;k<b.size();++k)cells[p+k]=b[k];}
 W get(U p,U n=4)const{W v=0;for(U k=0;k<n;++k)v|=W(cells.at(p+k))<<(8*k);return v;}
 std::span<std::uint8_t> bind_bytes(U,U)override{throw fc::UnsupportedCandidateNativeAbiPath("no mutable power binding");}
 std::span<const std::uint8_t> read_bytes(U p,U n)override{if(before_read)before_read(p,n);buffer.clear();for(U k=0;k<n;++k){if(cells.contains(p+k))buffer.push_back(cells.at(p+k));else if(constant_cells&&constant_cells->contains(p+k))buffer.push_back(constant_cells->at(p+k));else throw fc::UnsupportedCandidateNativeAbiPath("unavailable checked power bytes");}events.push_back({site,p,n,false,buffer});return {buffer.data(),short_site==site?(short_size?std::min(n,*short_size):n-(n?1u:0u)):n};}
 void write_bytes(U p,std::span<const std::uint8_t> b)override{if(before_write)before_write(p,b);events.push_back({site,p,U(b.size()),true,{b.begin(),b.end()}});for(U k=0;k<b.size();++k){if(fail_site==site&&k==prefix)throw fc::UnsupportedCandidateNativeAbiPath("partial power source store");cells[p+k]=b[k];}}
 U allocate_41da7b7c(U)override{throw fc::UnsupportedCandidateNativeAbiPath("no allocation");}
 void copy_4200c9a0(U,U,U)override{throw fc::UnsupportedCandidateNativeAbiPath("no whole copy");}
 void dispose_41da7be5(U,U)override{throw fc::UnsupportedCandidateNativeAbiPath("no free");}
 void dispose_aligned_41da7bf3(U,U,U)override{throw fc::UnsupportedCandidateNativeAbiPath("no aligned free");}
};
struct DataRange{U first,end;};
// Exact half-open whitelist. All gaps and unrelated/excluded tables stay
// unbound. These are addresses/extents, never an embedded original data blob.
constexpr std::array<DataRange,19> data_ranges{{
 {0x42166990,0x42166D98},{0x42166DA0,0x421675B0},{0x421675B0,0x421679B8},
 {0x421679C0,0x421681D0},{0x421681D0,0x421689D8},{0x421689E0,0x421699F0},{0x42169A10,0x4216A210},
 {0x420FD0B0,0x420FD0B8},{0x42166050,0x42166058},{0x42166060,0x42166068},{0x42166984,0x4216698C},
 {0x421699F0,0x42169A10},{0x4216AA80,0x4216AA88},{0x4216AA90,0x4216AB38},
 {0x4216BF80,0x4216BF8A},{0x4216BFD4,0x4216C004},{0x4216C010,0x4216C01A},
 {0x42528B28,0x42528B2C},{0x42528B58,0x42528B5C}}};
class BoundData{
 std::map<U,std::uint8_t> cells;
public:
 explicit BoundData(const char* path){
  std::ifstream in(path,std::ios::binary|std::ios::ate);
  if(!in||in.tellg()!=55578624)throw std::runtime_error("optional data image size unavailable or mismatched");
  in.seekg(0);std::vector<std::uint8_t> snapshot(55578624);
  if(!in.read(reinterpret_cast<char*>(snapshot.data()),std::streamsize(snapshot.size())))throw std::runtime_error("optional data snapshot is short");
  std::vector<std::uint8_t> object;
  struct Handles{BCRYPT_ALG_HANDLE algorithm{};BCRYPT_HASH_HANDLE hash{};~Handles(){if(hash)BCryptDestroyHash(hash);if(algorithm)BCryptCloseAlgorithmProvider(algorithm,0);}} h;
  if(BCryptOpenAlgorithmProvider(&h.algorithm,BCRYPT_SHA256_ALGORITHM,nullptr,0)!=0)throw std::runtime_error("SHA256 provider unavailable");
  DWORD size=0,done=0;
  if(BCryptGetProperty(h.algorithm,BCRYPT_OBJECT_LENGTH,reinterpret_cast<PUCHAR>(&size),sizeof(size),&done,0)!=0)throw std::runtime_error("SHA256 extent unavailable");
  object.resize(size);
  if(BCryptCreateHash(h.algorithm,&h.hash,object.data(),size,nullptr,0,0)!=0||BCryptHashData(h.hash,snapshot.data(),ULONG(snapshot.size()),0)!=0)throw std::runtime_error("SHA256 snapshot failed");
  std::array<std::uint8_t,32> digest{};
  if(BCryptFinishHash(h.hash,digest.data(),ULONG(digest.size()),0)!=0)throw std::runtime_error("SHA256 digest unavailable");
  constexpr char pin[]="682ce73b371349f87da6fd9365f8550e240dcdb97951e80445e70286275ad96e";
  constexpr char hex[]="0123456789abcdef";std::string actual;
  for(auto v:digest){actual+=hex[v>>4];actual+=hex[v&15];}
  if(actual!=pin)throw std::runtime_error("optional data image SHA256 mismatch");
  // Only this single verified immutable read snapshot supplies slices. No
  // reopen, executable mapping, original entry invocation or data printing.
  for(auto range:data_ranges)for(U at=range.first;at<range.end;++at)cells.emplace(at,snapshot.at(at-0x412A0000));
  check(cells.size()==14724,"all and only approved data bytes are exposed");
 }
 void apply(Memory& memory)const{
  memory.constant_cells=&cells;
  // Default literals must not shadow verified data. Only the two documented
  // mutable gate/report controls remain explicit fixture overrides.
  for(auto range:data_ranges)if(range.first!=0x42528B28&&range.first!=0x42528B58)
   for(U at=range.first;at<range.end;++at)memory.cells.erase(at);
 }
};
struct Phase{std::array<std::optional<U>,8> gp{};std::map<U,std::uint8_t> cells;};
struct AbiInputs final:fc::CandidateNativeAbiInputs{
 std::map<W,Phase> phases;std::vector<std::uint8_t> buffer;U queries{};std::optional<U> short_stack;U short_count{};
 U register_after_call(fc::CandidateNativeCallPhase p,R r)override{++queries;if(!phases.contains(p.ordinal)||!phases.at(p.ordinal).gp[U(r)])throw fc::UnsupportedCandidateNativeAbiPath("missing returned power GP");return *phases.at(p.ordinal).gp[U(r)];}
 std::span<const std::uint8_t> stack_bytes_after_call(fc::CandidateNativeCallPhase p,U a,U n)override{++queries;buffer.clear();if(!phases.contains(p.ordinal))throw fc::UnsupportedCandidateNativeAbiPath("missing returned power stack");for(U k=0;k<n;++k){const auto& m=phases.at(p.ordinal).cells;if(!m.contains(a+k))throw fc::UnsupportedCandidateNativeAbiPath("missing returned power byte");buffer.push_back(m.at(a+k));}return {buffer.data(),short_stack==a?std::min(n,short_count):n};}
 U exception_chain_head_at_entry()override{throw fc::UnsupportedCandidateNativeAbiPath("unused FS input");}
 U exception_chain_head_after_call(fc::CandidateNativeCallPhase)override{throw fc::UnsupportedCandidateNativeAbiPath("unused FS phase");}
};
struct FpInputs final:fc::CandidateNativeFpInputs{
 std::map<W,std::array<std::optional<B>,25>> phases;U queries{};
 std::span<const std::uint8_t> bytes_at_entry(K,U,U)override{++queries;throw fc::UnsupportedCandidateNativeAbiPath("missing initial power FP byte");}
 std::span<const std::uint8_t> bytes_after_call(fc::CandidateNativeCallPhase p,K k,U a,U n)override{++queries;if(!phases.contains(p.ordinal)||!phases.at(p.ordinal)[key_index(k)])throw fc::UnsupportedCandidateNativeAbiPath("missing returned power FP field");const auto& b=*phases.at(p.ordinal)[key_index(k)];if(a+n>b.size)throw fc::UnsupportedCandidateNativeAbiPath("short returned FP field");return {b.bytes.data()+a,n};}
};
struct Numeric final:fc::CandidateNativeFpInstructionBackend{
 NativeDoubleSseFixture sse;NativeFmodX87Fixture transfer;NativePowX87Fixture pow;U status_transports{};std::vector<I> requests;std::function<void(const I&,const View&)> observe;
 E prepare_instruction(const I& i,const View& before)override{requests.push_back(i);if(i.opcode==Op::Stmxcsr||i.opcode==Op::Fnstcw||i.opcode==Op::FnstswAx)++status_transports;if(observe)observe(i,before);switch(i.opcode){
 case Op::Stmxcsr:{E e{};e.completion=fc::CandidateNativeFpCompletion::Advanced;e.writeback=fc::CandidateNativeFpWriteback::Produced;e.result_destination=fc::CandidateNativeFpResultDestination::MemoryOperand;e.result=before.read_field({F::Mxcsr,0},0,4);return e;}
 case Op::Addsd:case Op::Mulsd:case Op::Subsd:case Op::Divsd:case Op::Addpd:case Op::Mulpd:case Op::Cvtdq2pd:case Op::Cvtsd2si32:return sse.prepare_instruction(i,before);
 case Op::Fld1:case Op::FcomSt:case Op::FcompSt:case Op::Fcompp:case Op::Fucompp:case Op::FucomipSt:case Op::FsubrSt:case Op::F2xm1:case Op::Fyl2x:case Op::Frndint:case Op::FucomSt:return pow.prepare_instruction(i,before);
 case Op::Fnstcw:case Op::Wait:case Op::Fldcw:case Op::FnstswAx:case Op::Fld64:case Op::Fld80:case Op::Fst64:case Op::Fstp64:case Op::Fstp32:case Op::Fstp80:case Op::FxchSt:case Op::FstpSt:case Op::FldSt:case Op::Fldz:case Op::Fabs:case Op::Fchs:case Op::Fscale:case Op::Fxam:case Op::Fcomp64:case Op::Fmul64:case Op::FaddpSt:return transfer.prepare_instruction(i,before);
 default:throw fc::UnsupportedCandidateNativeAbiPath("opcode outside approved one-instruction power router");}}
 U hardware()const{U s=0;for(const auto& row:sse.executions)for(auto n:row)s+=U(n);return s+pow.instructions+transfer.instructions;}
};
struct Large final:fc::CandidateNativeLargeFpInstructionBackend{
 fc::CandidateNativeLargeFpSourceJoinBackend actual{fc::CandidateNativeLargeFpProcessorProfile::ObservedAmdProtected32SourceJoin};std::vector<fc::CandidateNativeLargeFpInstruction> requests;std::function<void(const fc::CandidateNativeLargeFpInstruction&,const View&)> observe;
 fc::CandidateNativeLargeFpEffects prepare_large_instruction(const fc::CandidateNativeLargeFpInstruction& i,const View& v)override{requests.push_back(i);if(i.opcode==fc::CandidateNativeLargeFpOpcode::FnsaveProtected32)++image_saves;else ++image_restores;if(observe)observe(i,v);return actual.prepare_large_instruction(i,v);}
};
struct Case;
struct ReportRecord{bool sse;U selector,record,saved_control;std::array<W,4> words;};
struct Report final:fc::NativePowerSharedNativeEffects{
 Case& c;explicit Report(Case& f):c(f){};void phase(const Entry&,const View&,bool);void report_42051423(const Entry& e,const View& v)override{phase(e,v,false);}void report_420454d7(const Entry& e,const View& v)override{phase(e,v,true);}
};
struct Case{
 Memory memory;AbiInputs abi;FpInputs inputs;fc::CandidateNativeAbiState cpu;fc::CandidateNativeFpState fp;fc::CandidateNativeConditionState flags;Numeric& numeric;Origins origins;fc::RuntimeMathRoundNativeOrigins round;Large large;Report report;
 std::optional<fc::CandidateNativeX87ReservedEnvironment32> reserved;fc::NativePowerSharedNativeComponents components;U q,top;W x{},y{};fc::CandidateNativeCallBoundary call{};U reports{},tail_esp{};std::optional<U> expected_report_control;bool matched=false,constructed=false;std::set<U> rows,calls,returns;std::map<U,std::pair<U,U>> outgoing;std::vector<ReportRecord> report_records;Route route{};std::function<void(U)> on_row;std::function<void(const I&,const View&)> on_request;std::function<void(const fc::CandidateNativeLargeFpInstruction&,const View&)> on_large;std::function<void(const Entry&,const View&,Phase&,std::array<std::optional<B>,25>&)> on_report;
 explicit Case(Numeric& n,U residue=0,U initial_top=0,bool upper_xmm=true):cpu(memory,{0xD0000,0x140000,"authored complete power stack"},abi,1221),fp(inputs,1221),flags(1221),numeric(n),report(*this),components{report,numeric,origins,round,large,reserved,fc::CandidateNativeFpX87CompareStatusProfile::IntelSdm093},q(0x100000+residue),top(initial_top){
  for(U k=0;k<8;++k)cpu.define_register(R(k),0xA0B00000+k);cpu.define_register(R::Esp,q);cpu.define_register(R::Ebp,0x119000);flags.apply({All,0x895,0});
  for(K k:keys()){B b{};b.size=std::uint8_t(k.field==F::XmmRegister&&!upper_xmm?8u:width(k));for(U z=0;z<b.size;++z)b.bytes[z]=std::uint8_t(0x31+U(k.field)*7+z*13);fp.write_field(k,0,span(b));}
  for(U k=0;k<8;++k){B b{};b.size=std::uint8_t(upper_xmm?16:8);fp.write_field({F::XmmRegister,std::uint8_t(k)},0,span(b));}
  set(cw,0x27F,2);set(sw,top<<11,2);set(tw,0xFFFF,2);set({F::Mxcsr,0},0x1F80,4);
  for(U a=q-0x1000;a<q+0x80;++a)memory.cells[a]=0xA5;memory.put(0x42528B28,0);memory.put(0x42528B58,1);
  memory.put(0x42166984,0x3FE0000000000000ULL,8);memory.put(0x420FD0B0,0x3FE0000000000000ULL,8);memory.put(0x42166050,0x7FF0000000000000ULL,8);memory.put(0x42166060,0x8000000000000000ULL,8);
  memory.put(0x4216BF80,0xC000000000000000ULL,8);memory.put(0x4216BF88,0xFFFF,2);memory.put(0x4216C010,0x8000000000000000ULL,8);memory.put(0x4216C018,0x7FFF,2);
  memory.put(0x4216BFD4,0x7FEFFFFFFFFFFFFFULL,8);memory.put(0x4216BFDC,0x0010000000000000ULL,8);
  // Mathematical scalar constants: -1536, +1536, +infinity and +zero.
  memory.put(0x4216BFE4,0xC098000000000000ULL,8);memory.put(0x4216BFEC,0x4098000000000000ULL,8);memory.put(0x4216BFF4,0x7FF0000000000000ULL,8);memory.put(0x4216BFFC,0,8);
  constexpr std::array<U,4> rs{0x4205153A,0x4205153D,0x4205153F,0x42051542};for(U k=0;k<4;++k)round.instructions[k]=origins.value(rs[k]);
  fc::CandidateNativeX87ReservedEnvironment32 bits{};for(U k:{2u,3u,6u,7u,10u,11u,26u,27u})bits.bits[k]=bits.known_mask[k]=0xFF;bits.known_mask[19]=0xF8;reserved=bits;
  if(numeric.pow.profile.observed_fucomip_admitted)components.fucomip_profile=fc::CandidateNativeFpX87CompareStatusProfile::ObservedAmdFamily26Model68Stepping0MicrosoftHv;
 }
 void set(K k,W value,U size){const auto b=bits(value,size);fp.write_field(k,0,span(b));}
 void enter(W a,W b){x=a;y=b;route={x,y,matched,memory.get(0x42528B28)!=0,U(number(fp.read_field(cw,0,2))),U(number(fp.read_field({F::Mxcsr,0},0,4))),U(memory.get(0x42528B58))};memory.put(q,a,8);memory.put(q+8,b,8);call=cpu.begin_call(0x78001000,5);memory.events.clear();numeric.requests.clear();large.requests.clear();origins.queries.clear();}
 void run(bool traced=true);
 void normal(U returned_q=0){check(cpu.reg(R::Esp).read()==(returned_q?returned_q:q),"ordinary power owns actual plainRET without formal cleanup");check(cpu.reg(R::Ebp).read()==0x119000,"ordinary power preserves saved caller EBP");check(memory.get(q,8)==x&&memory.get(q+8,8)==y,"caller binary64 formals retain source-owned alias-free values");}
 B result(){const U t=U(number(fp.read_field(sw,0,2)))>>11&7;return fp.read_field({F::X87PhysicalRegister,std::uint8_t(t)},0,10);}
 std::array<B,25> snapshot(){std::array<B,25>a{};for(U k=0;k<25;++k)a[k]=fp.read_field(keys()[k],0,width(keys()[k]));return a;}
 void unchanged(const std::array<B,25>& old){const auto now=snapshot();for(U k=0;k<25;++k)check(same(old[k],now[k]),"failed operation retains full prior FP field snapshot");}
};
void Report::phase(const Entry& e,const View& v,bool sse){
 ++c.reports;check(e.native().call.instruction==(sse?0x4204AE21u:0x4205094Bu),"reporter is reached only through actual source CALL");check(e.native().call.return_eip==(sse?0x4204AE26u:0x42050950u),"reporter retains exact native return identity");
 const U at=e.native().call.entry_esp;auto word=[&](U p){const auto b=e.stack_bytes(p,4);U value=0;for(U k=0;k<4;++k)value|=U(b[k])<<(8*k);return value;};check(word(at)==e.native().call.return_eip,"opaque reporter receives its real source-owned CALL cell");
 if(sse){
  const U a=word(at+4),b=word(at+8),result=word(at+12),selector=word(at+16);
  const U tail=c.tail_esp?c.tail_esp:e.native().call.pre_call_esp+0x1Cu;
  check(a==tail+4&&b==tail+12&&result==tail-12,"SSE tail supplies literal three distinct current pointers without a synthetic callee");
  check(c.memory.get(a,8)==c.x&&c.memory.get(b,8)==c.y,"SSE reporter formals point to physical original input doubles");
  c.report_records.push_back({true,selector,result,0,{c.memory.get(a,8),c.memory.get(b,8),c.memory.get(result,8),0}});
 }else{
  const U selector=word(at+4),record=word(at+8),control=word(at+12);
  check(record==e.reg(R::Ecx).read()&&control==e.reg(R::Eax).read()&&selector==e.reg(R::Edx).read(),"x87 wrapper passes actual selector/record/control pointer registers as three formals");
  check(c.memory.get(record+4)==0x42166980&&c.memory.get(record+8,8)==c.x,"packed error record retains literal name pointer and first input");
  check(c.memory.get(control,2)==c.expected_report_control.value_or(c.route.control),"reporter saved-control formal points to the original current control word");
  c.report_records.push_back({false,selector,record,control,{c.memory.get(record),c.memory.get(record+8,8),c.memory.get(record+16,8),c.memory.get(record+24,8)}});
 }
 Phase p{};for(U k=0;k<8;++k)p.gp[k]=e.reg(R(k)).read();p.gp[U(R::Esp)]=e.native().call.pre_call_esp;
 std::array<std::optional<B>,25> f{};for(U k=0;k<25;++k)f[k]=v.read_field(keys()[k],0,width(keys()[k]));
 if(c.on_report)c.on_report(e,v,p,f);p.cells=c.memory.cells;c.abi.phases.emplace(e.native().call.phase.ordinal,std::move(p));c.inputs.phases.emplace(e.native().call.phase.ordinal,std::move(f));
}
}
#define FC_NATIVE_POWER_SHARED_TRACE(pc,cpu,fp,flags) (::power_entry_test::trace(pc,cpu,fp,flags))
#define evaluate_native_power_42032780_with_abi_ordinary evaluate_native_power_traced
#include "../src/native_power_shared_native.cpp"
#undef evaluate_native_power_42032780_with_abi_ordinary
#undef FC_NATIVE_POWER_SHARED_TRACE
namespace power_entry_test{
void Case::run(bool traced){
 active=[this](U pc,auto&,auto&,auto&){rows.insert(pc);if(std::binary_search(source_returns.begin(),source_returns.end(),pc))returns.insert(pc);memory.site=pc;if(pc==0x4204ADFE)tail_esp=cpu.reg(R::Esp).read();
  for(U site:{0x42046168u,0x4204617Cu,0x42046197u,0x420461BCu,0x420461FDu,0x42046208u,0x42046244u,0x4204627Fu,0x420462C6u,0x4204630Eu,0x4204AE21u,0x42050A97u,0x42050A9Eu}){
   if(pc==site){calls.insert(site);outgoing[site]={cpu.reg(R::Esp).read(),cpu.reg(R::Ebp).read()};}
   if(pc==site+5&&outgoing.contains(site)&&!constructed){const auto [esp,ebp]=outgoing.at(site);check(cpu.reg(R::Esp).read()==esp&&cpu.reg(R::Ebp).read()==ebp,"actual nested source CALL closes plainRET/current frame before caller cleanup");check(memory.get(esp-4)==site+5,"actual nested CALL return cell is retained at its issued physical token");}
  }if(on_row)on_row(pc);};
 numeric.observe=[this](const I& i,const View& before){memory.site=i.origin.evidence_instruction;if(i.origin.virtual_instruction){const auto want=origins.value(i.origin.evidence_instruction);check(i.origin.virtual_instruction==want.virtual_instruction&&i.origin.code_selector==want.code_selector&&i.origin.data_selector==want.data_selector&&i.origin.x87_opcode==want.x87_opcode,"each computational request retains independently mapped genuine origin");const auto r=std::find_if(origin_records.begin(),origin_records.end(),[&](auto v){return v.site==i.origin.evidence_instruction;});std::optional<U> token;if(r->base!=-2)token=r->displacement+(r->base==-1?0u:cpu.reg(R(r->base)).read());check(i.origin.memory_token==token&&i.captured_operand.size==r->input,"each computational memory token and captured extent follows the literal current operand");}if(on_request)on_request(i,before);};
 large.observe=[this](const auto& i,const View& before){memory.site=i.origin.evidence_instruction;if(on_large)on_large(i,before);};
 try{if(traced)fc::evaluate_native_power_traced(call,cpu,fp,flags,components);else fc::evaluate_native_power_42032780_with_abi_ordinary(call,cpu,fp,flags,components);}catch(...){auto& coverage=constructed?constructed_rows:prefix_rows;coverage.insert(rows.begin(),rows.end());active={};numeric.observe={};large.observe={};throw;}active={};numeric.observe={};large.observe={};
 auto& coverage=constructed?constructed_rows:matched?matched_rows:authored_rows;coverage.insert(rows.begin(),rows.end());
 if(constructed){constructed_calls.insert(calls.begin(),calls.end());constructed_returns.insert(returns.begin(),returns.end());}
 if(!constructed){for(U pc:rows)successful_routes.try_emplace(pc,route);for(U pc:origins.queries)successful_origin_routes.try_emplace(pc,route);ordinary_calls.insert(calls.begin(),calls.end());ordinary_returns.insert(returns.begin(),returns.end());if(traced)for(const auto& e:memory.events)if(e.count<108&&std::binary_search(source_sites.begin(),source_sites.end(),e.site)){if(e.write)successful_stores.try_emplace(e.site,AccessRoute{route,e.count});else if(!std::binary_search(source_calls.begin(),source_calls.end(),e.site))successful_reads.try_emplace(e.site,AccessRoute{route,e.count});}}
}
void basic_x87(Numeric& n){
 struct Row{W x,y,mantissa;U exponent;};constexpr Row data[]{{0x4000000000000000ULL,0x4008000000000000ULL,0x8000000000000000ULL,0x4002},{0x4000000000000000ULL,0xC008000000000000ULL,0x8000000000000000ULL,0x3FFC},{0x4010000000000000ULL,0x3FE0000000000000ULL,0x8000000000000000ULL,0x4000},
 {0xC000000000000000ULL,0x4008000000000000ULL,0x8000000000000000ULL,0xC002},{0xC000000000000000ULL,0x4000000000000000ULL,0x8000000000000000ULL,0x4001},{0xC000000000000000ULL,0xC008000000000000ULL,0x8000000000000000ULL,0xBFFC}};
 for(bool traced:{false,true})for(U residue=0;residue<16;++residue)for(const auto& r:data){Case c(n,residue);c.enter(r.x,r.y);c.run(traced);c.normal();const auto z=c.result();check(number(z)==r.mantissa&&U(z.bytes[8])+(U(z.bytes[9])<<8)==r.exponent,"literal analytic power-of-two anchor in authored x87 source corridor");check(c.reports==0,"ordinary exact finite anchor never needs a completed reporter result");}
}
void authored_sse_seed(Case& c){
 c.memory.put(0x42528B28,1);
 // Authored classification-only bindings, not an approximation of the
 // original coefficient tables. Only index0 is exposed; general finite
 // polynomial routes must use the separately pinned optional data corpus.
 c.memory.put(0x4216AA90,0x000FFFFFFFFFFFFFULL,8);c.memory.put(0x4216AA98,0,8);
 c.memory.put(0x4216AAA0,0x3FF0000000000000ULL,8);c.memory.put(0x4216AAA8,0,8);
 c.memory.put(0x4216AAB0,0x7FFFFFFFFFFFFFFFULL,8);c.memory.put(0x4216AAB8,0,8);
 c.memory.put(0x42166990,0x3FF0000000000000ULL,8);c.memory.put(0x42166DA0,0,8);c.memory.put(0x42166DA8,0,8);
 c.memory.put(0x4216AB00,0x7FF0000000000000ULL,8);c.memory.put(0x4216AB08,0xFFF0000000000000ULL,8);c.memory.put(0x4216AB10,0x8000000000000000ULL,8);
}
void early_sse(Numeric& n){
 struct Row{W x,y,mantissa;U exponent;};constexpr Row data[]{
  {0,0x4008000000000000ULL,0,0},
  {0x7FF0000000000000ULL,0x4008000000000000ULL,0x8000000000000000ULL,0x7FFF}};
 for(bool traced:{false,true})for(const auto& r:data){Case c(n);authored_sse_seed(c);c.enter(r.x,r.y);c.run(traced);c.normal();const auto z=c.result();check(number(z)==r.mantissa&&U(z.bytes[8])+(U(z.bytes[9])<<8)==r.exponent,"authored-table early classification result is a literal zero or infinity");check(c.reports==0,"classification case needs no reporter outcome");}
}
void matched_sse(Numeric& n,const BoundData& data){
 struct Row{W x,y,mantissa;U exponent;};constexpr Row rows[]{
  {0x4000000000000000ULL,0x4008000000000000ULL,0x8000000000000000ULL,0x4002},
  {0x4000000000000000ULL,0xC008000000000000ULL,0x8000000000000000ULL,0x3FFC},
  {0x4010000000000000ULL,0x3FE0000000000000ULL,0x8000000000000000ULL,0x4000},
  {0xC000000000000000ULL,0x4008000000000000ULL,0x8000000000000000ULL,0xC002},
  {0xC000000000000000ULL,0x4000000000000000ULL,0x8000000000000000ULL,0x4001}};
 for(bool traced:{false,true})for(U residue=0;residue<16;++residue)for(const auto& r:rows){Case c(n,residue);data.apply(c.memory);c.matched=true;c.memory.put(0x42528B28,1);c.enter(r.x,r.y);c.run(traced);c.normal();const auto z=c.result();check(number(z)==r.mantissa&&U(z.bytes[8])+(U(z.bytes[9])<<8)==r.exponent,"verified-data SSE route meets independent exact mathematical anchor");check(c.reports==0,"finite exact anchor never calls a whole-result reporter");}
}
void x87_specials(Numeric& n){
 struct Row{W x,y,mantissa;U exponent;};
 constexpr W inf=0x7FF0000000000000ULL,ni=0xFFF0000000000000ULL,one=0x3FF0000000000000ULL;
 constexpr Row rows[]{
  {inf,inf,0x8000000000000000ULL,0x7FFF},{0x4000000000000000ULL,inf,0x8000000000000000ULL,0x7FFF},
  {0x3FE0000000000000ULL,inf,0,0},{0x4000000000000000ULL,ni,0,0},
  {inf,0x4008000000000000ULL,0x8000000000000000ULL,0x7FFF},{inf,0xC008000000000000ULL,0,0},
  {ni,0x4008000000000000ULL,0x8000000000000000ULL,0xFFFF},{ni,0xC008000000000000ULL,0,0x8000},
  {inf,0,0x8000000000000000ULL,0x3FFF},{0,0,0x8000000000000000ULL,0x3FFF},
  {0,0x4008000000000000ULL,0,0},{0x8000000000000000ULL,0x4008000000000000ULL,0,0x8000},
  {one,inf,0x8000000000000000ULL,0x3FFF},{0xBFF0000000000000ULL,inf,0x8000000000000000ULL,0x3FFF}};
 U saves=0;
 for(bool traced:{false,true})for(const auto& r:rows){Case c(n);c.enter(r.x,r.y);c.run(traced);c.normal();const auto z=c.result();check(number(z)==r.mantissa&&U(z.bytes[8])+(U(z.bytes[9])<<8)==r.exponent,"full-entry x87 nonfinite and signed-zero literal");
  if(!c.large.requests.empty()){check(c.large.requests.size()==2&&c.large.requests[0].opcode==fc::CandidateNativeLargeFpOpcode::FnsaveProtected32&&c.large.requests[1].opcode==fc::CandidateNativeLargeFpOpcode::FrstorProtected32,"ordinary large corridor enters actual save then restore");++saves;}
 }
 check(saves!=0,"nonfinite ordinary corpus reaches real source image corridor");
}
void matched_power_grid(Numeric& n,const BoundData& data){
 struct Exponent{int value;W bits;};constexpr Exponent ys[]{{-8,0xC020000000000000ULL},{-4,0xC010000000000000ULL},{-3,0xC008000000000000ULL},{-2,0xC000000000000000ULL},{-1,0xBFF0000000000000ULL},{0,0},{1,0x3FF0000000000000ULL},{2,0x4000000000000000ULL},{3,0x4008000000000000ULL},{4,0x4010000000000000ULL},{8,0x4020000000000000ULL}};
 for(int xexp:{-1074,-1022,-1000,-100,-10,-1,0,1,10,100,500,1000,1023})for(bool negative:{false,true})for(auto y:ys){
  Case c(n);data.apply(c.memory);c.matched=true;c.memory.put(0x42528B28,1);c.enter(exact_power_two(xexp,negative),y.bits);c.run();c.normal();const auto expected=raw_binary64(exact_power_two(xexp*y.value,negative&&(y.value&1)!=0));
  if(!same(c.result(),expected)){std::cerr<<"matched analytic anchor x_exponent="<<xexp<<" negative="<<negative<<" y="<<y.value<<'\n';check(false,"matched-data integer-power-of-two grid raw result");}check(true,"matched-data analytic signed normal/subnormal/overflow/underflow anchor");
 }
}
bool is_nan(const B& value){return ((U(value.bytes[8])+(U(value.bytes[9])<<8))&0x7FFF)==0x7FFF&&number(value)!=0x8000000000000000ULL;}
void x87_nan_and_signed_pole(Numeric& n){
 constexpr W qnan=0x7FF8000000000001ULL,inf=0x7FF0000000000000ULL,one=0x3FF0000000000000ULL;
 for(auto x:{one,0x4000000000000000ULL,qnan}){Case c(n);c.enter(x,qnan);c.run();c.normal();check(x==one?same(c.result(),raw_binary64(one)):is_nan(c.result()),"x87 actual input-loader/FUCOMIP/following classification literal");check(c.rows.contains(0x42046208),"NaN exponent exercises second actual input-loader call and FUCOMIP corridor");}
 {Case c(n);c.enter(0x8000000000000000ULL,0xC008000000000000ULL);c.run();c.normal();check(same(c.result(),raw_binary64(inf|0x8000000000000000ULL)),"negative zero to negative odd integer proposes negative infinity");}
}
void matched_nonfinite_cases(Numeric& n,const BoundData& data){
 constexpr W inf=0x7FF0000000000000ULL,ni=0xFFF0000000000000ULL,one=0x3FF0000000000000ULL,half=0x3FE0000000000000ULL,two=0x4000000000000000ULL,nz=0x8000000000000000ULL;
 struct Row{W x,y,result;};constexpr Row rows[]{
 {0,inf,0},{0,ni,inf},{inf,inf,inf},{inf,ni,0},{ni,inf,inf},{ni,ni,0},
 {ni,0xBFE0000000000000ULL,0},{ni,half,inf},{ni,0xBFF0000000000000ULL,nz},{ni,one,ni},{ni,0xC000000000000000ULL,0},{ni,two,inf},
 {half,inf,0},{half,ni,inf},{half|nz,inf,0},{half|nz,ni,inf},{two,inf,inf},{two,ni,0},{two|nz,inf,inf},{two|nz,ni,0},{one,inf,one},{one,ni,one},{one|nz,inf,one},{one|nz,ni,one}};
 for(auto r:rows){Case c(n);data.apply(c.memory);c.matched=true;c.memory.put(0x42528B28,1);c.enter(r.x,r.y);c.run();c.normal();check(same(c.result(),raw_binary64(r.result)),"matched-data SSE nonfinite/sign/oddness mathematical anchor");}
 constexpr W qnan=0x7FF8000000000001ULL,snan=0x7FF0000000000001ULL;
 for(auto values:std::array<std::pair<W,W>,7>{{{qnan,one},{qnan,inf},{two,qnan},{inf,qnan},{one,qnan},{snan,one},{one|nz,qnan}}}){Case c(n);data.apply(c.memory);c.matched=true;c.memory.put(0x42528B28,1);c.enter(values.first,values.second);c.run();c.normal();check(values.first==one?same(c.result(),raw_binary64(one)):is_nan(c.result()),"matched-data SSE quiet/signaling NaN source result category");}
}
void finite_postprocessor_and_constructed_unary(Numeric& n){
 for(U control:{0x27Fu,0x37Fu}){Case c(n);c.memory.put(0x42528B58,0);c.set(cw,control,2);c.enter(0x4000000000000000ULL,0x4008000000000000ULL);c.run();c.normal();check(same(c.result(),raw_binary64(0x4020000000000000ULL))&&c.reports==0,"ordinary finite postprocessor skip path restores literal supported control");}
 for(bool unary:{false,true}){Case c(n);c.expected_report_control=0x25F;c.memory.put(0x42528B58,0);c.constructed=true;std::optional<W> old_hole;
  c.on_row=[&](U pc){if(pc==0x42050A74){const auto word=bits(0x25F,2);c.cpu.write_stack_bytes(c.cpu.reg(R::Esp).read(),span(word));}if(pc==0x42050A92&&unary)c.cpu.define_register(R::Edx,0x12);if(pc==0x42050A97)old_hole=c.memory.get(c.cpu.reg(R::Esp).read()-24,8);};
  c.on_report=[&](const Entry& e,const View&,Phase&,auto&){if(unary){check(old_hole.has_value(),"constructed unary path is reached through actual main CALL");check(c.memory.get(e.reg(R::Ecx).read()+16,8)==*old_hole,"unary packed record leaves its preexisting second-value hole untouched");}};
  c.enter(0x4008000000000000ULL,0x3FE0000000000000ULL);c.run();c.normal();check(c.report_records.size()==1&&c.report_records[0].words[0]==8&&c.report_records[0].selector==(unary?0x12u:0x1Du),"explicitly constructed saved-CW/selector changes reach real precision report type8 and selected wrapper");check(number(c.fp.read_field(cw,0,2))==0x25F&&(number(c.fp.read_field(sw,0,2))&0x20)!=0,"final control transport restores authored unmasked precision with pending sticky state, no later numeric instruction");if(unary)check(c.calls.contains(0x42050A97),"unproven ordinary unary-parent route is covered only as an explicit constructed case");
 }
}
void remaining_natural_and_constructed_routes(Numeric& n,const BoundData* data){
 {Case c(n);c.enter(0x8000000000000000ULL,0xC008000000000000ULL);c.run();c.normal();check(same(c.result(),raw_binary64(0xFFF0000000000000ULL)),"negative-zero odd negative power proposes signed negative infinity");}
 for(bool underflow:{false,true}){Case c(n);c.memory.put(0x42528B58,0);c.enter(0x4000000000000000ULL,underflow?0xC0AF400000000000ULL:0x40AF400000000000ULL);c.run();c.normal();const W proposal=underflow?0:0x7FF0000000000000ULL;check(same(c.result(),raw_binary64(proposal))&&c.report_records.size()==1&&c.report_records[0].words[0]==(underflow?4u:3u),"far x87 rescaled error intermediate reaches literal multiply-zero/infinity and error type");}
 if(data){struct Row{W x,y,result;};constexpr Row rows[]{
   {0x7FF0000000000000ULL,0xC008000000000000ULL,0},
   {0x7FF0000000000000ULL,0,0x3FF0000000000000ULL},{0x7FF0000000000000ULL,0x8000000000000000ULL,0x3FF0000000000000ULL},
   {0xFFF0000000000000ULL,0,0x3FF0000000000000ULL},{0xFFF0000000000000ULL,0x8000000000000000ULL,0x3FF0000000000000ULL}};

  for(const auto& r:rows){Case c(n);data->apply(c.memory);c.matched=true;c.memory.put(0x42528B28,1);c.enter(r.x,r.y);c.run();c.normal();check(same(c.result(),raw_binary64(r.result)),"matched-data remaining classification path yields literal source-owned proposal");}
  {Case c(n);data->apply(c.memory);c.matched=true;c.constructed=true;c.memory.put(0x42528B28,1);c.on_row=[&](U pc){if(pc==0x4204ACE8){const auto b=bits(0xBFF0000000000000ULL,8);c.cpu.write_stack_bytes(c.q,span(b));}};c.enter(0x3FF0000000000000ULL,0x7FF8000000000001ULL);c.run();check(c.cpu.reg(R::Esp).read()==c.q&&c.cpu.reg(R::Ebp).read()==0x119000&&c.memory.get(c.q,8)==0xBFF0000000000000ULL,"explicit constructed late-formal mutation retains actual frame and changed input");check(c.rows.contains(0x4204AD1A)&&same(c.result(),raw_binary64(0x3FF0000000000000ULL)),"otherwise unobserved minus-one branch is reached only after a labeled late input mutation");}
 }
 {Case c(n);c.constructed=true;c.on_row=[&](U pc){if(pc==0x42046290)c.cpu.define_register(R::Eax,1);};c.enter(0x7FF0000000000000ULL,0x7FF0000000000000ULL);c.run();c.normal();check(c.rows.contains(0x42046298)&&same(c.result(),raw_binary64(0x7FF0000000000000ULL)),"explicit post-real-special-child EAX mutation reaches otherwise unobserved parent fallback without fabricating a child callback");}
}
void error_records(Numeric& n,const BoundData* data){
 struct Row{W x,y,result;U type,sse_selector;bool nan;};
 constexpr Row rows[]{
  {0,0xC008000000000000ULL,0x7FF0000000000000ULL,2,0x1B,false},
  {0xC000000000000000ULL,0x3FE0000000000000ULL,0,1,0x1C,true},
  {0x4000000000000000ULL,0x409F400000000000ULL,0x7FF0000000000000ULL,3,0x18,false},
  {0x4000000000000000ULL,0xC09F400000000000ULL,0,4,0x19,false}};
 for(bool sse:{false,true})if(!sse||data)for(bool traced:{false,true})for(const auto& r:rows){
  Case c(n);if(sse){data->apply(c.memory);c.matched=true;c.memory.put(0x42528B28,1);}c.memory.put(0x42528B58,0);c.enter(r.x,r.y);c.run(traced);c.normal();check(c.reports==1&&c.report_records.size()==1,"actual error route enters one named reporter phase, not a completed power callback");
  const auto& record=c.report_records.front();check(record.sse==sse&&record.selector==(sse?r.sse_selector:0x1D),"error reporter receives its literal native selector");
  if(!sse)check(record.words[0]==r.type&&record.words[1]==r.x&&record.words[2]==r.y,"x87 packed record literal type and two physical binary64 inputs");
  if(r.nan){const auto b=c.result();check((U(b.bytes[8])+(U(b.bytes[9])<<8)&0x7FFF)==0x7FFF&&number(b)!=0x8000000000000000ULL,"domain source proposes a NaN before authored no-op reporter phase");}
  else{
   // x87 error records carry a source-rescaled intermediate. The unresolved
   // reporter may replace it; this authored phase deliberately leaves it.
   const W proposal=!sse&&r.type>=3?exact_power_two(r.type==3?464:-464):r.result;
   check(same(c.result(),raw_binary64(proposal)),"named no-op reporter returns the literal source proposal, not an invented algorithm outcome");
   if(!sse)check(record.words[3]==proposal,"packed error record publishes the independently derived rescaled intermediate");
  }
 }
}
std::array<int,6> condition_roles(fc::CandidateNativeConditionState& state){std::array<int,6> a{};U k=0;for(U mask:{1u,4u,0x10u,0x40u,0x80u,0x800u}){try{a[k]=state.read(mask)?1:0;}catch(const fc::UnsupportedCandidateNativeAbiPath&){a[k]=-1;}++k;}return a;}
void configure_route(Case& c,const Route& r,const BoundData* data){
 if(r.matched){if(!data)throw std::runtime_error("matched route needs explicit data");data->apply(c.memory);c.matched=true;}
 else if(r.sse)authored_sse_seed(c);
 c.memory.put(0x42528B28,r.sse?1:0);c.memory.put(0x42528B58,r.report_mode);c.set(cw,r.control,2);c.set({F::Mxcsr,0},r.mxcsr,4);c.enter(r.x,r.y);
}
void entry_controls_and_sparse_state(Numeric& n,const BoundData* data){
 {Case c(n,0,0,false);c.enter(0x4000000000000000ULL,0x4008000000000000ULL);c.run();c.normal();check(same(c.result(),raw_binary64(0x4020000000000000ULL)),"x87 gate does not require unused XMM high halves");rejected([&]{(void)c.fp.read_field({F::XmmRegister,0},8,8);},"unconsumed incoming XMM high half remains unavailable");}
 {Case c(n,0,0,false);authored_sse_seed(c);c.enter(0,0x4008000000000000ULL);rejected([&]{c.run();},"reached full-width source ANDPD requires genuine incoming high-half data");check(c.rows.contains(0x4204A63F)&&n.requests.size()==2,"missing raw half stops before table or numerical SSE acquisition");check(c.flags.read(All)==0x44&&c.cpu.reg(R::Esp).read()==c.call.entry_esp,"LEA cleanup retains gate CMP flags and actual entry stack on raw acquisition failure");}
 for(U control:{0x7Fu,0x27Fu,0x37Fu})for(U mxcsr:{0x1F80u,0x3F80u,0x1F00u}){Case c(n);c.set(cw,control,2);c.set({F::Mxcsr,0},mxcsr,4);c.memory.put(0x42528B28,1);if(data){data->apply(c.memory);c.matched=true;}else authored_sse_seed(c);
  const bool falls_back=mxcsr!=0x1F80;if(!falls_back&&!data)continue;c.enter(0x4000000000000000ULL,0x4008000000000000ULL);c.run();c.normal();check(same(c.result(),raw_binary64(0x4020000000000000ULL)),"literal result survives exact selected gate and supported current control variants");check(c.rows.contains(0x42046164)==falls_back,"MXCSR gate checks exact7F80 mask and preserves its branch through LEA");check(number(c.fp.read_field(cw,0,2))==control,"x87 source restores original current CW while SSE path transports it");}
 {Case c(n);c.set(cw,0x27E,2);c.set(sw,0x8081,2);c.enter(0x4000000000000000ULL,0x4008000000000000ULL);const auto old=c.snapshot();const U count=n.hardware();rejected([&]{c.run();},"supplied captured input plus prior pending cause prevents x87 numerical execution and normal return");c.unchanged(old);check(n.hardware()==count&&c.cpu.reg(R::Esp).read()==c.call.entry_esp-4,"pending stop retains the actual input-loader CALL prefix");}
}
void reached_origin_failures(Numeric& n,const BoundData* data){
 const auto routes=successful_origin_routes;
 for(const auto& [site,r]:routes){if(r.matched&&!data)continue;Case c(n);configure_route(c,r,data);c.origins.missing=site;std::optional<std::array<B,25>> old;std::map<U,std::uint8_t> memory;std::array<int,6> flags{};
  c.origins.observe=[&](U pc){if(pc==site){old=c.snapshot();memory=c.memory.cells;flags=condition_roles(c.flags);}};
  rejected([&]{c.run();},"missing reached origin stops exactly at source metadata consumption");check(old.has_value()&&c.origins.queries.back()==site,"origin failure uses only its reached site");c.unchanged(*old);check(c.memory.cells==memory&&condition_roles(c.flags)==flags,"metadata failure preserves preceding memory and integer condition roles");
 }
 {Case c(n);c.origins.mapped=false;c.enter(0x4000000000000000ULL,0x4008000000000000ULL);c.run();c.normal();check(same(c.result(),raw_binary64(0x4020000000000000ULL)),"unmapped code metadata does not fabricate or replace numerical values");for(F f:{F::X87InstructionPointer,F::X87InstructionSelector,F::X87Opcode,F::X87DataSelector})rejected([&]{(void)c.fp.read_field({f,0},0,f==F::X87InstructionPointer?4u:2u);},"unmapped computational environment stays unbound without host or evidence-PC fallback");}
}
void alignment_failures(Numeric& n,const BoundData* data){
 if(!data)return;
 for(U site:{0x4204A67Bu,0x4204A6F6u,0x4204A750u,0x4204A8B9u,0x4204AB37u,0x4204AEB5u}){if(!successful_routes.contains(site))continue;Case c(n);configure_route(c,successful_routes.at(site),data);c.constructed=true;std::optional<std::array<B,25>> old;U requests=0;std::array<int,6> flags{};
  c.on_row=[&](U pc){if(pc==site){c.cpu.define_register(R::Eax,c.cpu.reg(R::Eax).read()+1);old=c.snapshot();requests=U(n.requests.size());flags=condition_roles(c.flags);}};
  rejected([&]{c.run();},"constructed current misalignment rejects the exact legacy memory instruction");check(old.has_value()&&n.requests.size()==requests,"misaligned raw/packed operand invokes no numeric backend");c.unchanged(*old);check(condition_roles(c.flags)==flags,"alignment rejection preserves all prior condition roles");check(std::none_of(c.memory.events.begin(),c.memory.events.end(),[&](auto& e){return e.site==site;}),"misaligned source EA is rejected before any read or write at that site");
 }
}
void image_prefixes_and_current_pointer(Numeric& n){
 constexpr W inf=0x7FF0000000000000ULL;
 for(U prefix=0;prefix<108;++prefix){Case c(n);c.enter(inf,inf);c.memory.fail_site=0x4204627C;c.memory.prefix=prefix;std::optional<std::array<B,25>> old;U address=0;std::vector<std::uint8_t> wanted,previous;std::array<int,6> flags{};
  c.memory.before_write=[&](U at,std::span<const std::uint8_t> bytes){if(c.memory.site==0x4204627C){old=c.snapshot();address=at;wanted.assign(bytes.begin(),bytes.end());for(U k=0;k<bytes.size();++k)previous.push_back(c.memory.cells.at(at+k));flags=condition_roles(c.flags);}};
  rejected([&]{c.run();},"actual source FNSAVE partial checked-store stops before reset commit");check(old.has_value()&&wanted.size()==108&&c.large.requests.size()==1,"failed image store occurs after exactly one genuine save preparation");c.unchanged(*old);for(U k=0;k<108;++k)check(c.memory.cells.at(address+k)==(k<prefix?wanted[k]:previous[k]),"all108 exact partial image prefixes retain old suffix bytes");check(condition_roles(c.flags)==flags,"failed image store preserves integer condition roles");
 }
 for(U extent=0;extent<108;++extent){Case c(n);c.enter(inf,inf);c.memory.short_site=0x42046288;c.memory.short_size=extent;std::optional<std::array<B,25>> old;std::map<U,std::uint8_t> memory;
  c.memory.before_read=[&](U,U count){if(c.memory.site==0x42046288&&count==108){old=c.snapshot();memory=c.memory.cells;}};
  rejected([&]{c.run();},"each source FRSTOR short capture rejects before restore preparation");check(old.has_value()&&c.large.requests.size()==1,"short restore retains completed save/child source prefix only");c.unchanged(*old);check(c.memory.cells==memory,"restore short capture writes no memory");
 }
 {Case c(n);c.enter(inf,inf);c.constructed=true;c.on_row=[&](U pc){if(pc==0x42046288){const U old=c.cpu.reg(R::Ecx).read();for(U k=0;k<116;++k)c.memory.cells[0x500000+k]=c.memory.cells.at(old+k);c.cpu.define_register(R::Ecx,0x500000);}};c.run();c.normal();check(c.large.requests.back().origin.memory_token==0x500008u,"constructed returned ECX redirects DS image capture outside the stack envelope");check(n.requests.back().origin.memory_token==0x500000u&&same(c.result(),raw_binary64(inf)),"post-restore result load uses current DS pointer and actual copied result");}
 {Case c(n);c.reserved.reset();c.enter(0x4000000000000000ULL,0x4008000000000000ULL);c.run();c.normal();check(c.large.requests.empty(),"unreached optional reserved image inputs are never acquired");}
 {Case c(n);c.reserved.reset();c.enter(inf,inf);std::optional<std::array<B,25>> old;c.on_row=[&](U pc){if(pc==0x4204627C)old=c.snapshot();};rejected([&]{c.run();},"reached save cannot invent missing reserved environment bits");check(old.has_value()&&c.large.requests.empty(),"missing reserved binding fails before backend or memory publication");c.unchanged(*old);}
}
void image_format_and_child_join(Numeric& n){
 Case c(n);c.enter(0x7FF0000000000000ULL,0x7FF0000000000000ULL);std::optional<std::array<B,25>> saved;U token=0;std::array<std::uint8_t,108> image{};
 c.on_large=[&](const auto& i,const View&){if(i.opcode==fc::CandidateNativeLargeFpOpcode::FnsaveProtected32){saved=c.snapshot();token=*i.origin.memory_token;}};
 c.on_row=[&](U pc){if(pc==0x4204627F){check(saved.has_value()&&token==c.cpu.reg(R::Ecx).read()+8,"save image uses actual current DS pointer plus8");check(number(c.fp.read_field(cw,0,2))==0x37F&&number(c.fp.read_field(sw,0,2))==0&&number(c.fp.read_field(tw,0,2))==0xFFFF,"closed special child starts after real full masked environment reset");
   for(U k=0;k<108;++k)image[k]=c.memory.cells.at(token+k);auto word=[&](U p,U count){U value=0;for(U k=0;k<count;++k)value|=U(image[p+k])<<(8*k);return value;};
   check(word(0,2)==number((*saved)[0])&&word(4,2)==number((*saved)[1])&&word(8,2)==number((*saved)[2]),"image header contains actual prior CW/SW/full tags");
   check(word(12,4)==number((*saved)[21])&&word(16,2)==number((*saved)[22])&&(word(18,2)&0x7FF)==number((*saved)[20])&&word(20,4)==number((*saved)[23])&&word(24,2)==number((*saved)[24]),"image preserves genuine prior computational code/data environment");
   const U top=U(number((*saved)[1])>>11)&7;for(U slot=0;slot<8;++slot)for(U k=0;k<10;++k)check(image[28+slot*10+k]==(*saved)[3+((top+slot)&7)].bytes[k],"all eight physical raw payloads serialize in actual logical order including empty slots");
  }if(pc==0x42046284)for(U k=0;k<108;++k)check(c.memory.cells.at(token+k)==image[k],"real closed child cannot overwrite the disjoint saved image");
  if(pc==0x4204628B){check(saved.has_value(),"restore follows actual save and closed child");c.unchanged(*saved);}
 };c.run();c.normal();check(same(c.result(),raw_binary64(0x7FF0000000000000ULL)),"actual child output is loaded only after source restoration");
}
void observed_access_failures(Numeric& n,const BoundData* data){
 const auto stores=successful_stores,reads=successful_reads;
 for(const auto& [site,r]:stores){if(r.route.matched&&!data)continue;for(U prefix=0;prefix<r.count;++prefix){Case c(n);configure_route(c,r.route,data);c.memory.fail_site=site;c.memory.prefix=prefix;std::optional<std::array<B,25>> old;U at=0,esp=0;std::vector<std::uint8_t> before,wanted;std::array<int,6> flags{};
   c.memory.before_write=[&](U address,std::span<const std::uint8_t> b){if(c.memory.site==site&&!old){check(b.size()==r.count,"observed store retains its literal extent in replay");old=c.snapshot();at=address;esp=c.cpu.reg(R::Esp).read();flags=condition_roles(c.flags);wanted.assign(b.begin(),b.end());for(U k=0;k<b.size();++k)before.push_back(c.memory.cells.at(address+k));}};
   rejected([&]{c.run();},"each reached source store prefix rejects without subsequent native continuation");check(old.has_value(),"partial store replay reaches exact producer");c.unchanged(*old);check(c.cpu.reg(R::Esp).read()==esp&&condition_roles(c.flags)==flags,"failed store preserves actual pre-publication stack and conditions");for(U k=0;k<r.count;++k)check(c.memory.cells.at(at+k)==(k<prefix?wanted[k]:before[k]),"partial source store publishes only completed literal byte prefix");
  }}
 for(const auto& [site,r]:reads){if(r.route.matched&&!data)continue;for(U extent=0;extent<r.count;++extent){Case c(n);configure_route(c,r.route,data);c.memory.short_site=site;c.memory.short_size=extent;std::optional<std::array<B,25>> old;std::map<U,std::uint8_t> memory;std::array<int,6> flags{};U hardware=0;
   c.memory.before_read=[&](U,U){if(c.memory.site==site&&!old){old=c.snapshot();memory=c.memory.cells;flags=condition_roles(c.flags);hardware=n.hardware();}};
   rejected([&]{c.run();},"every reached native memory input short extent rejects at capture");check(old.has_value(),"short read replay reaches literal selected producer");c.unchanged(*old);check(c.memory.cells==memory&&condition_roles(c.flags)==flags&&n.hardware()==hardware,"short capture changes no FP/data/conditions and executes no numerical instruction");
  }}
}
void physical_return_failures(Numeric& n,const BoundData* data){
 for(U site:source_returns){if(!successful_routes.contains(site))continue;const auto r=successful_routes.at(site);if(r.matched&&!data)continue;for(bool corrupt:{false,true}){Case c(n);configure_route(c,r,data);c.constructed=corrupt;std::optional<std::array<B,25>> old;U esp=0,hardware=0;
   c.on_row=[&](U pc){if(pc==site){old=c.snapshot();esp=c.cpu.reg(R::Esp).read();hardware=n.hardware();if(corrupt){const auto b=bits(0xDEADBEEF,4);c.cpu.write_stack_bytes(esp,span(b));}else{c.memory.short_site=site;c.memory.short_size=3;c.abi.short_stack=esp;c.abi.short_count=3;}}};
   rejected([&]{c.run();},"each reached root or local-leaf RET checks its own actual current return cell");check(old.has_value()&&c.cpu.reg(R::Esp).read()==esp&&n.hardware()==hardware,"failed physical RET cannot advance stack or execute another instruction");c.unchanged(*old);
  }}
}
void reporter_current_and_poison(Numeric& n,const BoundData* data){
 for(bool sse:{false,true}){if(sse&&!data)continue;Case c(n);if(sse){data->apply(c.memory);c.matched=true;c.memory.put(0x42528B28,1);}c.memory.put(0x42528B58,0);c.constructed=true;constexpr U delta=0x2000,esp_delta=0x3000;constexpr W changed=0x4023000000000000ULL;
  c.on_report=[&](const Entry& e,const View&,Phase& p,auto&){const U old_bp=e.reg(R::Ebp).read(),old_sp=e.native().call.pre_call_esp;const U first=sse?old_sp:old_bp-0x20;for(U at=first;at<c.q+24;++at)c.memory.cells[at+delta]=c.memory.cells.at(at);
   if(sse){c.memory.put(old_sp+0x10+delta,changed,8);p.gp[U(R::Esp)]=old_sp+delta;}
   else{c.memory.put(old_bp-8+delta,changed,8);c.memory.put(old_bp+8+delta,0x37F,2);p.gp[U(R::Ebp)]=old_bp+delta;p.gp[U(R::Esp)]=old_sp+esp_delta;}
  };c.enter(sse?0:0xC000000000000000ULL,sse?0xC008000000000000ULL:0x3FE0000000000000ULL);c.run();c.normal(c.q+delta);check(same(c.result(),raw_binary64(changed)),"explicit constructed reporter phase feeds actual current source reload rather than completed wrapper/pow callback");if(!sse)check(number(c.fp.read_field(cw,0,2))==0x37F,"full parent follows relocated wrapper saved-control pointer");
 }
 {Case c(n);c.memory.put(0x42528B58,0);c.on_report=[&](const Entry& e,const View&,Phase&,auto&){const auto marker=bits(0x1234ABCD,4);e.native().storage.write_bytes(c.q+0x400,span(marker));throw fc::UnsupportedCandidateNativeAbiPath("authored reporter throw");};c.enter(0,0xC008000000000000ULL);rejected([&]{c.run();},"actual unresolved reporter failure propagates through source with no fake unwind");check(c.memory.get(c.q+0x400)==0x1234ABCD&&c.reports==1,"reporter failure retains completed checked-memory and call prefix");rejected([&]{(void)c.cpu.reg(R::Esp).read();},"reporter failure jointly poisons CPU");rejected([&]{(void)c.fp.read_field(sw,0,2);},"reporter failure jointly poisons FP");rejected([&]{(void)c.flags.read(0);},"reporter failure jointly poisons conditions");}
}
void late_phase_availability(Numeric& n,const BoundData* data){
 for(R missing:{R::Esp,R::Ebp}){Case c(n);c.memory.put(0x42528B58,0);c.on_report=[&](const Entry&,const View&,Phase& p,auto&){p.gp[U(missing)].reset();};c.enter(0,0xC008000000000000ULL);rejected([&]{c.run();},"missing required actual reporter-returned frame word cannot reuse entry GP");check(c.reports==1&&n.requests.back().origin.evidence_instruction==0x42050930,"missing current frame stops after actual record FSTP and reporter prefix");}
 {Case c(n);c.memory.put(0x42528B58,0);c.on_report=[&](const Entry& e,const View&,Phase&,auto&){c.abi.short_stack=e.reg(R::Ebp).read()+8;c.abi.short_count=1;};c.enter(0,0xC008000000000000ULL);rejected([&]{c.run();},"late current saved-CW capture cannot use entry backing instead of returned phase");check(c.reports==1&&n.requests.back().origin.evidence_instruction==0x42050953,"late control failure preserves actual result reload and prevents further control/RET work");}
 if(data){
  {Case c(n);data->apply(c.memory);c.matched=true;c.memory.put(0x42528B28,1);U requests=0;c.on_report=[&](const Entry& e,const View&,Phase&,auto&){c.abi.short_stack=e.native().call.pre_call_esp+0x10;c.abi.short_count=7;requests=U(n.requests.size());};c.enter(0,0xC008000000000000ULL);rejected([&]{c.run();},"SSE tail requires all8 actual returned local-result bytes");check(c.reports==1&&n.requests.size()==requests,"short returned result stops before FLD preparation after actual reporter call");}
  {Case c(n);data->apply(c.memory);c.matched=true;c.memory.put(0x42528B28,1);c.on_report=[](const Entry&,const View&,Phase& p,auto&){for(U k=0;k<8;++k)if(R(k)!=R::Esp)p.gp[k].reset();};c.enter(0,0xC008000000000000ULL);c.run(false);check(c.cpu.reg(R::Esp).read()==c.q&&same(c.result(),raw_binary64(0x7FF0000000000000ULL)),"SSE tail finishes with only the required actual returned ESP and FP/data fields");for(R r:{R::Ebp,R::Eax,R::Ecx,R::Edx,R::Ebx,R::Esi,R::Edi})rejected([&]{(void)c.cpu.reg(r).read();},"unused returned GP stays unavailable instead of retaining entry seed");}
 }
}
void source_stale_commit_prefixes(Numeric& n){
 for(U site:{0x42046274u,0x4204627Cu}){Case c(n);c.constructed=true;c.enter(0x7FF0000000000000ULL,0x7FF0000000000000ULL);std::optional<std::array<B,25>> old;U target=0,hardware=0;std::vector<std::uint8_t> intended;
  c.memory.before_write=[&](U at,std::span<const std::uint8_t> b){if(c.memory.site==site&&!old){old=c.snapshot();target=at;intended.assign(b.begin(),b.end());hardware=n.hardware();c.fp.copy_field({F::XmmRegister,0},0,{F::XmmRegister,0},0,16);}};
  rejected([&]{c.run();},"constructed storage-side generation change rejects a stale prepared numeric/image commit");check(old.has_value()&&n.hardware()==hardware,"stale commit stops after checked store without another instruction");c.unchanged(*old);for(U k=0;k<intended.size();++k)check(c.memory.cells.at(target+k)==intended[k],"full checked store remains even though stale FP commit is rejected");
 }
}
void exact_coverage(const char* output,bool has_matched_data){
 for(const auto* set:{&authored_rows,&matched_rows,&constructed_rows,&prefix_rows})for(U pc:*set)check(std::binary_search(source_sites.begin(),source_sites.end(),pc),"runtime main/vector trace contains no row outside the pinned exact880-site set");
 for(U pc:ordinary_calls)check(std::binary_search(source_calls.begin(),source_calls.end(),pc),"ordinary actual main CALL belongs to the pinned13-site set");
 for(U pc:ordinary_returns)check(std::binary_search(source_returns.begin(),source_returns.end(),pc),"ordinary actual main RET belongs to the pinned26-site set");
 if(has_matched_data){
  std::set<U> ordinary=authored_rows;ordinary.insert(matched_rows.begin(),matched_rows.end());
  const std::set<U> extra{0x42046298,0x4204629D,0x4204AD1A,0x4204AD1C,0x42050A84,0x42050A85,0x42050A87,0x42050A8B,0x42050A8D,0x42050A97,0x42050A9C,0x42050A9D};
  std::set<U> expected(source_sites.begin(),source_sites.end());for(U pc:extra)expected.erase(pc);
  check(ordinary==expected,"successful ordinary authored/matched-data union is exact868 with fixed12 constructed-only exclusions");
  auto all=ordinary;all.insert(constructed_rows.begin(),constructed_rows.end());check(all==std::set<U>(source_sites.begin(),source_sites.end()),"exact880 own main/vector union requires all12 clearly constructed additions");
  auto calls=ordinary_calls;calls.insert(constructed_calls.begin(),constructed_calls.end());auto returns=ordinary_returns;returns.insert(constructed_returns.begin(),constructed_returns.end());
  check(calls==std::set<U>(source_calls.begin(),source_calls.end())&&returns==std::set<U>(source_returns.begin(),source_returns.end()),"all13 actual main CALLs and26 completed main/local RET sites are covered with provenance split");
  auto wanted_calls=std::set<U>(source_calls.begin(),source_calls.end());wanted_calls.erase(0x42050A97);auto wanted_returns=std::set<U>(source_returns.begin(),source_returns.end());wanted_returns.erase(0x4204AD1C);wanted_returns.erase(0x42050A9D);
  check(ordinary_calls==wanted_calls&&ordinary_returns==wanted_returns,"ordinary calls12/returns24 remain distinct from constructed unary/identity routes");
 }
 if(output){std::ofstream out(output);if(!out)throw std::runtime_error("explicit coverage output cannot be written");auto emit=[&](const char* name,const std::set<U>& sites){out<<'['<<name<<"]\n";for(U pc:sites)out<<std::hex<<pc<<'\n';};emit("authored_success",authored_rows);emit("matched_data_success",matched_rows);emit("constructed",constructed_rows);emit("unavailable_prefix",prefix_rows);emit("ordinary_calls",ordinary_calls);emit("ordinary_returns",ordinary_returns);emit("constructed_calls",constructed_calls);emit("constructed_returns",constructed_returns);if(!out)throw std::runtime_error("coverage output failed");}
}
}
int main(int argc,char** argv){using namespace power_entry_test;try{
 const char* image=nullptr;const char* coverage=nullptr;
 for(int k=1;k<argc;++k){if(k+1>=argc)throw std::runtime_error("power test option requires an explicit file");const std::string_view key(argv[k]);if(key=="--data-image"&&!image)image=argv[++k];else if(key=="--coverage"&&!coverage)coverage=argv[++k];else throw std::runtime_error("unknown or repeated power test option");}
 Numeric n;stage="authored x87 anchors";basic_x87(n);stage="authored early SSE";early_sse(n);stage="x87 special/image routes";x87_specials(n);stage="x87 NaN and signed pole";x87_nan_and_signed_pole(n);stage="authored error records";error_records(n,nullptr);stage="finite postprocessor and constructed unary";finite_postprocessor_and_constructed_unary(n);
 std::optional<BoundData> data;
 if(image){stage="verified data acquisition";data.emplace(image);stage="matched-data SSE anchors";matched_sse(n,*data);stage="matched-data power grid";matched_power_grid(n,*data);stage="matched-data nonfinite cases";matched_nonfinite_cases(n,*data);stage="matched-data error records";error_records(n,&*data);}
 stage="remaining source corridors";remaining_natural_and_constructed_routes(n,data?&*data:nullptr);
 stage="entry controls and sparse raw state";entry_controls_and_sparse_state(n,data?&*data:nullptr);
 stage="reached origin failures";reached_origin_failures(n,data?&*data:nullptr);
 stage="alignment failures";alignment_failures(n,data?&*data:nullptr);
 stage="image prefixes/current pointer";image_prefixes_and_current_pointer(n);
 stage="image format and closed child";image_format_and_child_join(n);
 stage="source memory prefixes";observed_access_failures(n,data?&*data:nullptr);
 stage="physical returns";physical_return_failures(n,data?&*data:nullptr);
 stage="reporter current frame and poison";reporter_current_and_poison(n,data?&*data:nullptr);
 stage="late returned phase availability";late_phase_availability(n,data?&*data:nullptr);
 stage="stale source commits";source_stale_commit_prefixes(n);stage="exact coverage";exact_coverage(coverage,image!=nullptr);
 std::cout<<"native power draft: "<<checks<<" assertions; authored-success="<<authored_rows.size()<<", matched-data-success="<<matched_rows.size()<<", constructed="<<constructed_rows.size()<<", unavailable-prefix="<<prefix_rows.size()<<" main/vector rows; calls="<<ordinary_calls.size()<<", returns="<<ordinary_returns.size()<<"; hardware="<<n.hardware()<<", admissions="<<n.pow.profile.admission_instructions<<", virtual-status="<<n.status_transports<<", image-prepares-save/restore="<<image_saves<<'/'<<image_restores<<"; optional_data="<<(image?"verified682ce73b+14724bytes":"not supplied")<<"; gate/report controls authored; no historical runtime parity or full acceptance claim\n";return 0;
 }catch(const std::exception& e){std::cerr<<"native power after "<<checks<<" ("<<stage<<"): "<<e.what()<<'\n';return 1;}}
