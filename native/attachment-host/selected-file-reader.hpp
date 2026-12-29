#pragma once
#include "attachment-host.hpp"
namespace dotty_attachment::windows_selected {
// Private trusted native host only. No raw path/bool approval IPC.
std::optional<Meta> probe(std::wstring const& selected_path);
std::optional<ReadResult> read_png(Meta const& approved,size_t cap);
}
