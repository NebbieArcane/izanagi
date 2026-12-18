#include "eleutheria/area_tools.hpp"

#include "eleutheria/area_io.hpp"
#include "eleutheria/workspace.hpp"
#include "eleutheria/world.hpp"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <iomanip>
#include <map>
#include <sstream>

namespace eleutheria {

namespace {

bool is_space(char c) {
  return std::isspace(static_cast<unsigned char>(c)) != 0;
}

std::string trim_copy(const std::string& value) {
  std::size_t start = 0;
  while(start < value.size() && is_space(value[start])) {
    ++start;
  }
  std::size_t end = value.size();
  while(end > start && is_space(value[end - 1])) {
    --end;
  }
  return value.substr(start, end - start);
}

bool starts_with(const std::string& text, const std::string& prefix) {
  return text.size() >= prefix.size() && text.compare(0, prefix.size(), prefix) == 0;
}

/** Testo su una sola riga: newline/tab diventano spazi, spazi ripetuti compressi. */
std::string one_line(const std::string& value) {
  std::string out;
  out.reserve(value.size());
  bool last_space = true;
  for(const char c : value) {
    if(is_space(c)) {
      if(!last_space) {
        out.push_back(' ');
      }
      last_space = true;
    } else {
      out.push_back(c);
      last_space = false;
    }
  }
  while(!out.empty() && out.back() == ' ') {
    out.pop_back();
  }
  return out;
}

std::string padded6(std::int64_t vnum) {
  std::ostringstream out;
  out << std::setw(6) << std::setfill('0') << vnum;
  return out.str();
}

// ---------------------------------------------------------------------------
// Commenti reset
// ---------------------------------------------------------------------------

// Stesse etichette usate dall'editor stanze per le note E (stile aree di produzione).
const char* const kEquipCommentPrefix[] = {
    "Speciale",       "Dito destro",    "Dito sinistro",  "Collo 1",
    "Collo 2",        "Sul corpo",      "Sulla testa",    "Sulle gambe",
    "Ai piedi",       "Sulle mani",     "Sulle braccia",  "Come scudo",
    "Intorno",        "In vita",        "Polso destro",   "Polso sinistro",
    "Impugnato",      "In mano",        "Sulla schiena",  "Orecchio destro",
    "Orecchio sinistro", "Sugli occhi", "Arma caricata",  "Simbolo clan",
};
constexpr std::int64_t kEquipCommentPrefixCount =
    static_cast<std::int64_t>(sizeof(kEquipCommentPrefix) / sizeof(kEquipCommentPrefix[0]));

const char* const kDirectionLabels[] = {"nord", "est", "sud", "ovest", "alto", "basso"};
const char* const kDoorStateLabels[] = {"aperta", "chiusa", "chiusa a chiave"};

bool is_section_or_init_comment(const std::string& body) {
  if(body.find("*****") != std::string::npos) {
    return true;
  }
  std::string trimmed = trim_copy(body);
  if(!trimmed.empty() && trimmed.front() == '!') {
    trimmed.erase(trimmed.begin());
    trimmed = trim_copy(trimmed);
  }
  return starts_with(trimmed, "Inizializzazione");
}

/** Vecchi commenti basati sul nome: "* M: ...", "* O: ...", "* Door in room ...". */
bool is_legacy_name_comment(const std::string& body) {
  const std::string trimmed = trim_copy(body);
  if(trimmed.empty() || is_section_or_init_comment(trimmed)) {
    return false;
  }
  std::string scan = trimmed;
  while(!scan.empty() && (scan.front() == '*' || scan.front() == ' ' || scan.front() == '\t')) {
    scan.erase(scan.begin());
  }
  if(!scan.empty() && scan.front() == '!') {
    scan.erase(scan.begin());
  }
  if(starts_with(scan, "Door in room") || starts_with(scan, "door in room")) {
    return true;
  }
  for(const char* prefix : {"O:", "M:", "P:", "E:", "G:", "D:"}) {
    if(starts_with(scan, prefix)) {
      return true;
    }
  }
  return false;
}

/** Risolve i nomi dalle mappe dell'area; segnala se qualcosa non e' stato trovato. */
class NameLookup {
 public:
  explicit NameLookup(const Area& area) : area_(area) {}

  bool missing() const { return missing_; }
  void reset() { missing_ = false; }

  std::string mob(std::int64_t vnum) {
    const auto it = area_.mobiles.find(vnum);
    if(it != area_.mobiles.end()) {
      return clean(it->second.short_descr.empty() ? it->second.name : it->second.short_descr);
    }
    return fallback();
  }

  std::string obj(std::int64_t vnum) {
    const auto it = area_.objects.find(vnum);
    if(it != area_.objects.end()) {
      return clean(it->second.short_description.empty() ? it->second.name
                                                        : it->second.short_description);
    }
    return fallback();
  }

  std::string room(std::int64_t vnum) {
    const auto it = area_.rooms.find(vnum);
    if(it != area_.rooms.end()) {
      return clean(it->second.name);
    }
    return fallback();
  }

 private:
  std::string clean(const std::string& raw) {
    std::string out = one_line(strip_mud_colors(raw));
    return out.empty() ? fallback() : out;
  }
  std::string fallback() {
    missing_ = true;
    return "xxx";
  }

  const Area& area_;
  bool missing_ = false;
};

bool is_syncable_reset(char command) {
  switch(command) {
    case 'M':
    case 'O':
    case 'E':
    case 'G':
    case 'P':
    case 'D':
      return true;
    default:
      return false;
  }
}

std::string build_inline_note(const ResetCommand& cmd, NameLookup& names) {
  switch(cmd.command) {
    case 'M':
      // M: if mob max_world room max_room
      return "Mob " + std::to_string(cmd.arg1) + " (" + names.mob(cmd.arg1) +
             ") nella stanza " + std::to_string(cmd.arg3) + " (" + names.room(cmd.arg3) + ")";
    case 'O':
      // O: if obj max_world room max_room
      return "Carica oggetto " + std::to_string(cmd.arg1) + " (" + names.obj(cmd.arg1) +
             ") nella stanza " + std::to_string(cmd.arg3) + " (" + names.room(cmd.arg3) + ")";
    case 'E': {
      // E: if obj max_world equip_pos
      std::string prefix = "Equip";
      if(cmd.arg3 >= 0 && cmd.arg3 < kEquipCommentPrefixCount) {
        prefix = kEquipCommentPrefix[cmd.arg3];
      }
      return prefix + ": " + padded6(cmd.arg1) + " (" + names.obj(cmd.arg1) + ")";
    }
    case 'G':
      // G: if obj max_world
      return "In inventario: " + padded6(cmd.arg1) + " (" + names.obj(cmd.arg1) + ")";
    case 'P':
      // P: if obj max_world container
      return "Dentro " + padded6(cmd.arg3) + " (" + names.obj(cmd.arg3) + "): " +
             padded6(cmd.arg1) + " (" + names.obj(cmd.arg1) + ")";
    case 'D': {
      // D: if room dir state
      const std::string dir =
          (cmd.arg2 >= 0 && cmd.arg2 < 6) ? kDirectionLabels[cmd.arg2]
                                          : "dir " + std::to_string(cmd.arg2);
      const std::string state =
          (cmd.arg3 >= 0 && cmd.arg3 < 3) ? kDoorStateLabels[cmd.arg3]
                                          : "stato " + std::to_string(cmd.arg3);
      return "Uscita " + dir + " della stanza " + std::to_string(cmd.arg1) + " (" +
             names.room(cmd.arg1) + "): " + state;
    }
    default:
      return {};
  }
}

/**
 * Sostituisce/aggiunge la nota "*!" in cmd.comment, tenendo il testo libero che la precede
 * e l'eventuale coda dopo una nota gia' corretta. Ritorna true se il commento e' cambiato.
 */
bool apply_inline_note(ResetCommand& cmd, const std::string& note, bool keep_existing_if_present) {
  const std::string existing = trim_copy(cmd.comment);
  std::string prefix;
  std::string existing_note;
  bool has_note = false;
  const std::size_t bang = existing.find("*!");
  if(bang != std::string::npos) {
    has_note = true;
    prefix = trim_copy(existing.substr(0, bang));
    existing_note = trim_copy(existing.substr(bang + 2));
  } else if(!is_legacy_name_comment(existing)) {
    prefix = existing;
  }

  if(has_note && keep_existing_if_present) {
    return false;
  }
  if(has_note && starts_with(existing_note, note)) {
    return false;  // gia' corretta (eventuale coda libera preservata)
  }

  const std::string wanted = "*! " + note;
  const std::string next = prefix.empty() ? wanted : prefix + "  " + wanted;
  if(next == cmd.comment) {
    return false;
  }
  cmd.comment = next;
  return true;
}

// ---------------------------------------------------------------------------
// Vnum duplicati
// ---------------------------------------------------------------------------

/** Legge i vnum dalle righe "#123" di un file .mob/.obj (ignora il terminatore #99999). */
std::vector<std::int64_t> scan_vnum_headers(const std::filesystem::path& file) {
  std::vector<std::int64_t> out;
  std::ifstream in(file, std::ios::binary);
  if(!in) {
    return out;
  }
  std::string line;
  while(std::getline(in, line)) {
    if(line.size() < 2 || line[0] != '#') {
      continue;
    }
    std::size_t i = 1;
    while(i < line.size() && std::isdigit(static_cast<unsigned char>(line[i])) != 0) {
      ++i;
    }
    if(i == 1) {
      continue;
    }
    std::size_t j = i;
    while(j < line.size() && is_space(line[j])) {
      ++j;
    }
    if(j != line.size()) {
      continue;
    }
    const std::string digits = line.substr(1, i - 1);
    if(digits == "99999" || digits.size() > 18) {
      continue;
    }
    out.push_back(std::stoll(digits));
  }
  return out;
}

void collect_duplicates(const std::map<std::int64_t, std::vector<std::string>>& seen,
                        const char* kind, std::vector<DuplicateVnumHit>* out) {
  for(const auto& [vnum, folders] : seen) {
    if(folders.size() < 2) {
      continue;
    }
    std::vector<std::string> sorted = folders;
    std::sort(sorted.begin(), sorted.end());
    for(const auto& folder : sorted) {
      out->push_back(DuplicateVnumHit{vnum, folder, kind});
    }
  }
}

}  // namespace

// ---------------------------------------------------------------------------
// Uscite
// ---------------------------------------------------------------------------

bool is_legacy_bracket_exit_description(const std::string& exit_description) {
  const std::string trimmed = trim_copy(exit_description);
  if(trimmed.size() < 5 || trimmed.front() != '[') {
    return false;
  }
  std::size_t index = 1;
  while(index < trimmed.size() && std::isdigit(static_cast<unsigned char>(trimmed[index])) != 0) {
    ++index;
  }
  while(index < trimmed.size() && is_space(trimmed[index])) {
    ++index;
  }
  return index > 1 && index < trimmed.size() && trimmed[index] == '(';
}

bool should_auto_sync_exit_description(const std::string& exit_description,
                                       const std::string& destination_name,
                                       const std::string* previous_destination_name) {
  const std::string trimmed = trim_copy(exit_description);
  if(trimmed.empty()) {
    return false;
  }
  if(is_legacy_bracket_exit_description(exit_description)) {
    return false;
  }
  if(exit_description == destination_name) {
    return false;
  }
  if(previous_destination_name != nullptr) {
    if(exit_description == *previous_destination_name) {
      return true;
    }
    if(trimmed == trim_copy(*previous_destination_name)) {
      return true;
    }
  }
  return trimmed == trim_copy(destination_name);
}

ExitAlignmentReport align_all_inbound_exit_descriptions(Area& area) {
  ExitAlignmentReport report;
  for(auto& [from_vnum, room] : area.rooms) {
    for(int dir = 0; dir < kMaxExits; ++dir) {
      Exit& exit = room.exits[static_cast<std::size_t>(dir)];
      if(!exit.present) {
        continue;
      }
      ++report.exits_checked;
      if(exit.to_room <= 0) {
        continue;
      }
      const auto dest = area.rooms.find(exit.to_room);
      if(dest == area.rooms.end()) {
        ++report.exits_missing_destination;
        continue;
      }
      const std::string& dest_name = dest->second.name;
      if(exit.general_description == dest_name) {
        ++report.exits_already_ok;
        continue;
      }
      if(!should_auto_sync_exit_description(exit.general_description, dest_name)) {
        continue;
      }
      ExitAlignmentChange change;
      change.from_vnum = from_vnum;
      change.from_room_name = room.name;
      change.direction = dir;
      change.to_vnum = exit.to_room;
      change.old_description = exit.general_description;
      change.new_description = dest_name;
      report.changes.push_back(std::move(change));

      exit.general_description = dest_name;
      area.dirty_rooms.insert(from_vnum);
      ++report.exits_aligned;
    }
  }
  if(report.exits_aligned > 0) {
    area.dirty = true;
  }
  return report;
}

// ---------------------------------------------------------------------------
// Commenti zon
// ---------------------------------------------------------------------------

bool sync_zone_reset_comments(Zone& zone, const Area& area) {
  NameLookup names(area);
  bool changed = false;
  std::vector<ResetCommand> kept;
  kept.reserve(zone.commands.size());

  for(ResetCommand cmd : zone.commands) {
    if(cmd.is_comment) {
      const std::string body = trim_copy(cmd.raw_line);
      if(!body.empty() && body.front() == '*' && is_legacy_name_comment(body)) {
        changed = true;
        continue;
      }
      kept.push_back(std::move(cmd));
      continue;
    }
    if(is_syncable_reset(cmd.command)) {
      names.reset();
      const std::string note = build_inline_note(cmd, names);
      if(!note.empty()) {
        // Con riferimenti fuori area e nota gia' presente: non sovrascrivere con "xxx".
        if(apply_inline_note(cmd, note, names.missing())) {
          changed = true;
        }
      }
    }
    kept.push_back(std::move(cmd));
  }

  if(changed) {
    zone.commands = std::move(kept);
  }
  return changed;
}

bool sync_all_zone_reset_comments(Area& area) {
  bool changed = false;
  for(auto& [num, zone] : area.zones) {
    if(sync_zone_reset_comments(zone, area)) {
      area.dirty_zones.insert(num);
      changed = true;
    }
  }
  if(changed) {
    area.dirty = true;
  }
  return changed;
}

// ---------------------------------------------------------------------------
// Duplicati workspace
// ---------------------------------------------------------------------------

DuplicateVnumReport find_workspace_duplicate_entity_vnums(
    const std::filesystem::path& workspace_root) {
  DuplicateVnumReport report;
  const Workspace workspace = make_workspace(workspace_root);
  const std::vector<WorkspaceArea> areas = scan_workspace_areas(workspace);

  std::map<std::int64_t, std::vector<std::string>> mob_seen;
  std::map<std::int64_t, std::vector<std::string>> obj_seen;
  for(const auto& wa : areas) {
    std::filesystem::path base;
    try {
      base = area_base_from_path(wa.path);
    } catch(...) {
      continue;
    }
    for(const std::int64_t vnum : scan_vnum_headers(base.string() + ".mob")) {
      mob_seen[vnum].push_back(wa.folder_name);
    }
    for(const std::int64_t vnum : scan_vnum_headers(base.string() + ".obj")) {
      obj_seen[vnum].push_back(wa.folder_name);
    }
  }
  collect_duplicates(mob_seen, "mob", &report.mobiles);
  collect_duplicates(obj_seen, "obj", &report.objects);
  return report;
}

}  // namespace eleutheria
