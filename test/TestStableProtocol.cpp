#include <WeaselIPCData.h>
#include "LegacyWeaselIPCData.h"
#include <boost/archive/text_wiarchive.hpp>
#include <boost/archive/text_woarchive.hpp>
#include <cstdio>
#include <cstdlib>
#include <sstream>
#include <string>

static void Check(bool condition, const char* message) {
  if (!condition) {
    std::fprintf(stderr, "%s\n", message);
    std::exit(1);
  }
}

template <class T>
static std::wstring Encode(const T& value) {
  std::wostringstream stream;
  {
    boost::archive::text_woarchive archive(stream);
    archive << value;
  }
  return stream.str();
}

template <class T>
static T Decode(const std::wstring& wire) {
  T value;
  std::wistringstream stream(wire);
  boost::archive::text_wiarchive archive(stream);
  archive >> value;
  return value;
}

int main() {
  // LegacyWeaselIPCData.h is generated verbatim from tag 0.17.4, with only its
  // weasel namespace renamed. This exercises the old and new archive types in
  // both directions rather than assuming a successful new/new roundtrip proves
  // compatibility with still-running desktop applications.
  weasel::UIStyle style;
  style.font_face = L"Microsoft YaHei, Twemoji Mozilla";
  style.label_font_face = L"Segoe UI";
  style.comment_font_face = L"Microsoft YaHei";
  style.font_point = 14;
  style.label_font_point = 12;
  style.comment_font_point = 10;
  style.min_width = 160;
  style.margin_x = 8;
  style.margin_y = 9;
  style.vertical_text_with_wrap = true;
  style.paging_on_scroll = true;
  style.client_caps = 1;
  const auto patched_wire = Encode(style);
  const auto legacy_style = Decode<weasel_legacy::UIStyle>(patched_wire);
  const auto legacy_wire = Encode(legacy_style);
  Check(legacy_wire == patched_wire,
        "UIStyle archive differs from the original 0.17.4 format");
  Check(Encode(Decode<weasel::UIStyle>(legacy_wire)) == legacy_wire,
        "Patched reader cannot preserve an old client style archive");

  weasel::CandidateInfo candidates;
  candidates.currentPage = 2;
  candidates.totalPages = 4;
  candidates.highlighted = 1;
  candidates.candies = {weasel::Text(L"candidate with spaces"),
                        weasel::Text(L"\U0001f440")};
  candidates.labels = {weasel::Text(L"1"), weasel::Text(L"2")};
  candidates.comments = {weasel::Text(L"comment"), weasel::Text(L"")};
  const auto candidate_wire = Encode(candidates);
  const auto old_candidates =
      Decode<weasel_legacy::CandidateInfo>(candidate_wire);
  Check(Encode(old_candidates) == candidate_wire,
        "Candidate archive differs from the original 0.17.4 format");
  Check(Encode(Decode<weasel::CandidateInfo>(Encode(old_candidates))) ==
            candidate_wire,
        "Patched reader cannot preserve an old candidate archive");
  std::puts("Old/new style and candidate IPC compatibility checks passed.");
}
