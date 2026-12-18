#pragma once

#include <string>
#include <string_view>
#include <vector>

namespace eleutheria {

enum class SpecialProcKind {
  Mob = 0,
  Obj = 1,
  Room = 2,
};

struct SpecialProcEntry {
  const char* name;
  SpecialProcKind kind;
};

/** Baseline da Server feature/comandi-immortali (specialproc_*.cpp). */
const std::vector<SpecialProcEntry>& embedded_special_procs();

bool special_proc_names_equal(std::string_view left, std::string_view right);
const SpecialProcEntry* find_embedded_special_proc(std::string_view name);
bool is_known_special_proc(char assignment_kind, std::string_view name,
                           const std::vector<std::string>* extra_names = nullptr);
/** assignment_kind: 'M'/'O'/'R'. True se kind embedded incompatibile. */
bool special_proc_kind_mismatch(char assignment_kind, std::string_view name);

}  // namespace eleutheria
