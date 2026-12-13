// Fuzzes the profiler trace reporter (profiler/reporter, the code behind the
// print_profile tool): a serialized GraphProfile (a .binarypb trace log) is
// accumulated and printed with every column.
#include <cstddef>
#include <cstdint>
#include <sstream>

#include "mediapipe/framework/calculator_profile.pb.h"
#include "mediapipe/framework/profiler/reporter/reporter.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  mediapipe::GraphProfile profile;
  if (!profile.ParseFromArray(data, static_cast<int>(size))) return -1;
  mediapipe::reporter::Reporter reporter;
  if (!reporter.set_columns({"*"}).ok()) return 0;
  reporter.Accumulate(profile);
  std::ostringstream out;
  reporter.Report()->Print(out);
  return 0;
}
