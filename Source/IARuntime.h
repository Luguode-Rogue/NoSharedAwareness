#pragma once
#include <F4SE/Version.h>

namespace IA {
 // An executable needs a verified bridge ABI as well as function addresses.
 // Do not select a profile using a minor version or runtime family alone.
 inline constexpr auto classic = F4SE::RUNTIME_1_10_163;
 inline constexpr bool supported(const REL::Version& v) { return v == classic; }
}
