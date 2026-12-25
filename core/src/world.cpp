#include "eleutheria/world.hpp"

#include "eleutheria/english_lexicon.hpp"
#include "eleutheria/mud_colors.hpp"
#include "eleutheria/mud_text.hpp"
#include "eleutheria/special_proc_catalog.hpp"
#include "eleutheria/text_lines.hpp"
#include "eleutheria/workspace_index.hpp"

#include <cctype>
#include <ostream>
#include <set>
#include <string_view>
#include <unordered_set>

namespace eleutheria {
namespace {

constexpr std::int64_t kActSpec = 1;  // ACT_SPEC / catalog bit 0

std::string describe_external_ref(const char* what, std::int64_t vnum,
                                  const IndexedEntity* found) {
  if(found != nullptr) {
    return std::string(what) + " " + std::to_string(vnum) + " in altra area workspace (" +
           found->area_name + ")";
  }
  return std::string(what) + " " + std::to_string(vnum) +
         " non nel workspace (placeholder accettato)";
}

void add_missing_ref(std::vector<ValidationIssue>* issues, const char* kind_tag,
                     std::int64_t issue_vnum, const char* what, std::int64_t ref_vnum,
                     const IndexedEntity* found) {
  if(found != nullptr) {
    issues->push_back(ValidationIssue{ValidationIssue::Severity::Info, kind_tag, issue_vnum,
                                      describe_external_ref(what, ref_vnum, found)});
    return;
  }
  issues->push_back(ValidationIssue{
      ValidationIssue::Severity::Error, kind_tag, issue_vnum,
      std::string(what) + " " + std::to_string(ref_vnum) + " assente dall'area e dal workspace"});
}

void check_text_field(std::vector<ValidationIssue>* issues, const std::string& kind,
                      std::int64_t vnum, const std::string& label, const std::string& text,
                      int max_line_length) {
  if(max_line_length > 0) {
    const TextLineLengthReport lines = check_text_line_lengths(text, max_line_length);
    for(const auto& over : lines.overlong) {
      issues->push_back(ValidationIssue{
          ValidationIssue::Severity::Warning, kind, vnum,
          label + " riga " + std::to_string(over.line_number) + " troppo lunga (" +
              std::to_string(over.length) + " > " + std::to_string(max_line_length) + ")"});
    }
  }
  const std::size_t bad = count_non_mud_ascii_chars(text);
  if(bad > 0) {
    issues->push_back(ValidationIssue{
        ValidationIssue::Severity::Warning, kind, vnum,
        label + " contiene " + std::to_string(bad) +
            " caratteri non-ASCII (il client aspetta e'/a'/o')"});
  }
  const std::vector<std::string> english = find_english_tokens(text);
  if(!english.empty()) {
    issues->push_back(ValidationIssue{
        ValidationIssue::Severity::Warning, "english_text", vnum,
        label + ": possibili termini inglesi (" + join_english_tokens(english) + ")"});
  }
}

}  // namespace

std::size_t ValidationReport::error_count() const {
  std::size_t count = 0;
  for(const auto& issue : issues) {
    if(issue.severity == ValidationIssue::Severity::Error) {
      ++count;
    }
  }
  return count;
}

std::size_t ValidationReport::warning_count() const {
  std::size_t count = 0;
  for(const auto& issue : issues) {
    if(issue.severity == ValidationIssue::Severity::Warning) {
      ++count;
    }
  }
  return count;
}

std::size_t ValidationReport::info_count() const {
  std::size_t count = 0;
  for(const auto& issue : issues) {
    if(issue.severity == ValidationIssue::Severity::Info) {
      ++count;
    }
  }
  return count;
}

std::vector<ValidationIssue> validate_area(const Area& area, const WorkspaceEntityIndex* index,
                                           const ValidationOptions& options) {
  std::vector<ValidationIssue> issues;

  auto add = [&](ValidationIssue::Severity sev, const std::string& kind, std::int64_t vnum,
                 const std::string& msg) {
    issues.push_back(ValidationIssue{sev, kind, vnum, msg});
  };

  for(const auto& [vnum, room] : area.rooms) {
    if(room.name.empty()) {
      add(ValidationIssue::Severity::Warning, "room", vnum, "Nome stanza vuoto");
    }
    check_text_field(&issues, "room", vnum, "nome", room.name, options.max_line_length);
    check_text_field(&issues, "room", vnum, "descrizione", room.description,
                     options.max_line_length);
    for(const auto& ed : room.extras) {
      check_text_field(&issues, "room", vnum, "extra", ed.description, options.max_line_length);
    }
    for(int d = 0; d < kMaxExits; ++d) {
      const Exit& ex = room.exits[static_cast<std::size_t>(d)];
      if(!ex.present) {
        continue;
      }
      check_text_field(&issues, "room", vnum, "uscita " + std::to_string(d),
                       ex.general_description, options.max_line_length);
      if(ex.to_room >= 0 && area.rooms.find(ex.to_room) == area.rooms.end()) {
        const IndexedEntity* found = index ? index->find_room(ex.to_room) : nullptr;
        add_missing_ref(&issues, "room", vnum, "Uscita verso stanza", ex.to_room, found);
      }
    }
  }

  for(const auto& [vnum, mob] : area.mobiles) {
    check_text_field(&issues, "mob", vnum, "short", mob.short_descr, options.max_line_length);
    check_text_field(&issues, "mob", vnum, "long", mob.long_descr, options.max_line_length);
    check_text_field(&issues, "mob", vnum, "descrizione", mob.description,
                     options.max_line_length);
    const MobExpEstimate xp = estimate_mob_exp(mob);
    if(xp.bonus_unusually_high) {
      add(ValidationIssue::Severity::Error, "mob", vnum,
          "bonus XP " + std::to_string(mob.exp) +
              " troppo alto (rischio overflow GET_EXP; usa 1-4 o XP fisso negativo)");
    }
    if(mob.letter == 'S' && mob.level >= 10 && mob.hit_dice_n <= 1 && mob.hit_dice_s <= 1 &&
       mob.hit_dice_b <= 0) {
      add(ValidationIssue::Severity::Warning, "mob", vnum,
          "tipo S con livello " + std::to_string(mob.level) +
              ": gli HP usano i dadi hit, non il livello; preferisci A/N/B/L con hit bonus");
    }
  }

  for(const auto& [vnum, obj] : area.objects) {
    check_text_field(&issues, "obj", vnum, "short", obj.short_description,
                     options.max_line_length);
    check_text_field(&issues, "obj", vnum, "descrizione", obj.description,
                     options.max_line_length);
    for(const auto& ed : obj.extras) {
      check_text_field(&issues, "obj", vnum, "extra", ed.description, options.max_line_length);
    }
  }

  for(const auto& [num, zone] : area.zones) {
    bool chain_has_container = false;
    bool chain_has_mob = false;
    bool saw_mc_chain = false;
    for(const auto& cmd : zone.commands) {
      if(cmd.is_comment) {
        continue;
      }
      if(cmd.if_flag == 0) {
        chain_has_container = false;
        chain_has_mob = false;
      }

      if(cmd.command == 'M' && area.mobiles.find(cmd.arg1) == area.mobiles.end()) {
        const IndexedEntity* found = index ? index->find_mob(cmd.arg1) : nullptr;
        add_missing_ref(&issues, "zone", num, "Reset M mob", cmd.arg1, found);
      }
      if((cmd.command == 'O' || cmd.command == 'G' || cmd.command == 'E' || cmd.command == 'P') &&
         area.objects.find(cmd.arg1) == area.objects.end()) {
        const IndexedEntity* found = index ? index->find_obj(cmd.arg1) : nullptr;
        const std::string label = std::string("Reset ") + cmd.command + " oggetto";
        add_missing_ref(&issues, "zone", num, label.c_str(), cmd.arg1, found);
      }
      if((cmd.command == 'M' || cmd.command == 'O') && cmd.arg3 >= 0 &&
         area.rooms.find(cmd.arg3) == area.rooms.end()) {
        const IndexedEntity* found = index ? index->find_room(cmd.arg3) : nullptr;
        const std::string label = std::string("Reset ") + cmd.command + " stanza";
        add_missing_ref(&issues, "zone", num, label.c_str(), cmd.arg3, found);
      }
      if(cmd.command == 'D' && area.rooms.find(cmd.arg1) == area.rooms.end()) {
        const IndexedEntity* found = index ? index->find_room(cmd.arg1) : nullptr;
        add_missing_ref(&issues, "zone", num, "Reset D stanza", cmd.arg1, found);
      }

      // Lint semantica comandi-immortali (formato .zon invariato / develop-safe).
      if(cmd.command == 'O' && cmd.arg2 == 0 && cmd.arg4 == 0) {
        add(ValidationIssue::Severity::Warning, "zone", num,
            "Reset O oggetto #" + std::to_string(cmd.arg1) +
                " senza tetto mondo (arg2) ne' stanza (arg4): su comandi-immortali "
                "si accumula a ogni reset");
      }
      if(cmd.command == 'P' && !chain_has_container) {
        add(ValidationIssue::Severity::Warning, "zone", num,
            "Reset P oggetto #" + std::to_string(cmd.arg1) +
                " senza O/G/E/P contenitore a monte nella catena if_flag "
                "(su comandi-immortali P usa l'ultimo contenitore di contesto)");
      }
      if(cmd.command == 'C' && cmd.if_flag != 0 && chain_has_mob) {
        saw_mc_chain = true;
      }

      if(cmd.command == 'O' || cmd.command == 'G' || cmd.command == 'E' || cmd.command == 'P') {
        chain_has_container = true;
      }
      if(cmd.command == 'M' || cmd.command == 'C') {
        chain_has_mob = true;
      }
    }
    if(saw_mc_chain) {
      add(ValidationIssue::Severity::Info, "zone", num,
          "Catena M/C con if_flag: su comandi-immortali usa zone_slots (posti); "
          "su develop il runtime e' diverso ma il file .zon resta valido");
    }
  }

  for(const auto& [keeper, shop] : area.shops) {
    if(area.mobiles.find(shop.keeper) == area.mobiles.end()) {
      const IndexedEntity* found = index ? index->find_mob(shop.keeper) : nullptr;
      add_missing_ref(&issues, "shop", shop.keeper, "shopkeeper mob", shop.keeper, found);
    }
    if(shop.in_room > 0 && area.rooms.find(shop.in_room) == area.rooms.end()) {
      const IndexedEntity* found = index ? index->find_room(shop.in_room) : nullptr;
      add_missing_ref(&issues, "shop", shop.keeper, "shop in_room", shop.in_room, found);
    }
    for(const auto produce : shop.producing) {
      if(produce < 0) {
        continue;
      }
      if(area.objects.find(produce) == area.objects.end()) {
        const IndexedEntity* found = index ? index->find_obj(produce) : nullptr;
        add_missing_ref(&issues, "shop", shop.keeper, "shop produce oggetto", produce, found);
      }
    }
  }

  std::vector<std::string> extra_spe_names;
  extra_spe_names.reserve(options.known_special_procs.size());
  for(const auto& name : options.known_special_procs) {
    extra_spe_names.push_back(name);
  }

  std::set<std::pair<char, std::int64_t>> spe_assignments;
  std::unordered_set<std::int64_t> spe_mobs;
  for(const auto& sa : area.specials) {
    if(sa.is_comment) {
      continue;
    }
    if(sa.name.empty()) {
      add(ValidationIssue::Severity::Error, "spe", sa.vnum, "special senza nome procedura");
    } else {
      if(!is_known_special_proc(sa.kind, sa.name, &extra_spe_names)) {
        add(ValidationIssue::Severity::Warning, "spe", sa.vnum,
            "special '" + sa.name +
                "' non nel catalogo Server (ne' nella lista extra)");
      } else if(special_proc_kind_mismatch(sa.kind, sa.name)) {
        add(ValidationIssue::Severity::Warning, "spe", sa.vnum,
            "special '" + sa.name + "' non e' del tipo atteso per " +
                std::string(1, sa.kind) + " (filtro medit/oedit su comandi-immortali)");
      }
    }
    const auto key = std::make_pair(sa.kind, sa.vnum);
    if(!spe_assignments.insert(key).second) {
      add(ValidationIssue::Severity::Warning, "spe", sa.vnum,
          std::string("assegnazione special duplicata per ") + sa.kind + " #" +
              std::to_string(sa.vnum));
    }
    if(sa.kind == 'M') {
      spe_mobs.insert(sa.vnum);
      if(area.mobiles.find(sa.vnum) == area.mobiles.end()) {
        const IndexedEntity* found = index ? index->find_mob(sa.vnum) : nullptr;
        add_missing_ref(&issues, "spe", sa.vnum, "special mob", sa.vnum, found);
      } else if((area.mobiles.at(sa.vnum).act & kActSpec) == 0) {
        add(ValidationIssue::Severity::Warning, "spe", sa.vnum,
            "mob ha special proc ma flag ACT_SPEC non impostato");
      }
    } else if(sa.kind == 'O' && area.objects.find(sa.vnum) == area.objects.end()) {
      const IndexedEntity* found = index ? index->find_obj(sa.vnum) : nullptr;
      add_missing_ref(&issues, "spe", sa.vnum, "special oggetto", sa.vnum, found);
    } else if(sa.kind == 'R' && area.rooms.find(sa.vnum) == area.rooms.end()) {
      const IndexedEntity* found = index ? index->find_room(sa.vnum) : nullptr;
      add_missing_ref(&issues, "spe", sa.vnum, "special stanza", sa.vnum, found);
    }
  }

  for(const auto& [vnum, mob] : area.mobiles) {
    if((mob.act & kActSpec) != 0 && spe_mobs.count(vnum) == 0) {
      add(ValidationIssue::Severity::Warning, "spe", vnum,
          "mob ha ACT_SPEC ma nessuna riga M nel .spe");
    }
  }

  return issues;
}

ValidationReport validate_area_report(const Area& area, const WorkspaceEntityIndex* index,
                                      const ValidationOptions& options) {
  ValidationReport report;
  report.issues = validate_area(area, index, options);
  return report;
}

std::string strip_mud_colors(std::string_view text) {
  // Per etichette lista: togli $c/$$c, a capo → spazio, spazi multipli compressi.
  std::string out = strip_mud_color_codes(std::string(text));
  for(char& c : out) {
    if(c == '\n' || c == '\r') {
      c = ' ';
    }
  }
  std::string compact;
  bool space = false;
  for(char c : out) {
    if(c == ' ' || c == '\t') {
      if(!space && !compact.empty()) {
        compact.push_back(' ');
        space = true;
      }
      continue;
    }
    space = false;
    compact.push_back(c);
  }
  while(!compact.empty() && compact.back() == ' ') {
    compact.pop_back();
  }
  return compact;
}

namespace {

std::string hash_vnum(std::int64_t vnum) {
  return "#" + std::to_string(vnum);
}

}  // namespace

std::string room_list_label(const Room& room) {
  return hash_vnum(room.vnum) + " " + strip_mud_colors(room.name);
}

std::string mob_list_label(const Mobile& mob) {
  const std::string& raw = mob.short_descr.empty() ? mob.name : mob.short_descr;
  return hash_vnum(mob.vnum) + " " + strip_mud_colors(raw);
}

std::string obj_list_label(const GameObject& obj) {
  const std::string& raw =
      obj.short_description.empty() ? obj.name : obj.short_description;
  return hash_vnum(obj.vnum) + " " + strip_mud_colors(raw);
}

std::string zone_list_label(const Zone& zone) {
  return hash_vnum(zone.number) + " " + strip_mud_colors(zone.name) + " (top " +
         std::to_string(zone.top) + ")";
}

Zone* zone_for_room(Area& area, std::int64_t room_vnum) {
  for(auto& [_, zone] : area.zones) {
    for(const auto& cmd : zone.commands) {
      if(!cmd.is_comment && (cmd.command == 'M' || cmd.command == 'O') &&
         cmd.arg3 == room_vnum) {
        return &zone;
      }
    }
  }
  for(auto& [_, zone] : area.zones) {
    if(room_vnum <= zone.top) {
      return &zone;
    }
  }
  if(!area.zones.empty()) {
    return &area.zones.begin()->second;
  }
  return nullptr;
}

const Zone* zone_for_room(const Area& area, std::int64_t room_vnum) {
  return zone_for_room(const_cast<Area&>(area), room_vnum);
}

namespace {

void keep_token_if_same(std::int64_t edited_value, std::string& edited_token,
                        std::int64_t previous_value, const std::string& previous_token) {
  if(edited_value == previous_value && !previous_token.empty()) {
    edited_token = previous_token;
  }
}

}  // namespace

void preserve_flag_tokens(Room& edited, const Room& previous) {
  keep_token_if_same(edited.room_flags, edited.room_flags_token, previous.room_flags,
                     previous.room_flags_token);
  keep_token_if_same(edited.tele_mask, edited.tele_mask_token, previous.tele_mask,
                     previous.tele_mask_token);
  // Conserva le righe grezze: al save write_* le riusa solo se ancora valide.
  edited.flags_line_raw = previous.flags_line_raw;
  for(std::size_t i = 0; i < edited.exits.size(); ++i) {
    if(!edited.exits[i].present || !previous.exits[i].present) {
      continue;
    }
    keep_token_if_same(edited.exits[i].exit_info, edited.exits[i].exit_info_token,
                       previous.exits[i].exit_info, previous.exits[i].exit_info_token);
    edited.exits[i].data_line_raw = previous.exits[i].data_line_raw;
  }
}

void preserve_flag_tokens(Mobile& edited, const Mobile& previous) {
  keep_token_if_same(edited.act, edited.act_token, previous.act, previous.act_token);
  keep_token_if_same(edited.affected_by, edited.affected_by_token, previous.affected_by,
                     previous.affected_by_token);
  keep_token_if_same(edited.immune, edited.immune_token, previous.immune, previous.immune_token);
  keep_token_if_same(edited.m_immune, edited.m_immune_token, previous.m_immune,
                     previous.m_immune_token);
  keep_token_if_same(edited.susc, edited.susc_token, previous.susc, previous.susc_token);
}

int clamp_mob_resist_value(int value) {
  if(value < kMobResistMin) {
    return kMobResistMin;
  }
  if(value > kMobResistMax) {
    return kMobResistMax;
  }
  return value;
}

void clamp_mob_resist_values(Mobile& mob) {
  for(int& value : mob.resist_values) {
    value = clamp_mob_resist_value(value);
  }
}

void mob_resist_values_from_bits(Mobile& mob) {
  constexpr std::int64_t kWeaponPlusBits = (1LL << 14) | (1LL << 15) | (1LL << 16) | (1LL << 17);
  for(int i = 0; i < kMobResistCount; ++i) {
    const std::int64_t bit = 1LL << i;
    if((mob.m_immune & bit) != 0) {
      mob.resist_values[static_cast<std::size_t>(i)] = 100;
    } else if((mob.immune & bit) != 0) {
      mob.resist_values[static_cast<std::size_t>(i)] = ((bit & kWeaponPlusBits) != 0) ? 0 : 50;
    } else if((mob.susc & bit) != 0) {
      mob.resist_values[static_cast<std::size_t>(i)] = -100;
    } else {
      mob.resist_values[static_cast<std::size_t>(i)] = 0;
    }
  }
}

void mob_resist_bits_from_values(Mobile& mob) {
  constexpr std::int64_t kWeaponPlusBits = (1LL << 14) | (1LL << 15) | (1LL << 16) | (1LL << 17);
  clamp_mob_resist_values(mob);
  mob.immune = 0;
  mob.m_immune = 0;
  mob.susc = 0;
  mob.immune_token.clear();
  mob.m_immune_token.clear();
  mob.susc_token.clear();
  for(int i = 0; i < kMobResistCount; ++i) {
    const int value = mob.resist_values[static_cast<std::size_t>(i)];
    const std::int64_t bit = 1LL << i;
    if(value >= 100) {
      mob.m_immune |= bit;
    } else if(value >= 50 && (bit & kWeaponPlusBits) == 0) {
      mob.immune |= bit;
    } else if(value <= -50) {
      mob.susc |= bit;
    }
  }
  mob.has_immunities = true;
}

const char* resist_type_file_name(int index) {
  static constexpr const char* kNames[kMobResistCount] = {
      "FIRE",     "COLD",   "LIGHTNING", "FORCE",    "BLUDGEONING", "PIERCING",
      "SLASHING", "ACID",   "POISON",    "NECROTIC", "SLEEP",       "CHARM",
      "HOLD",     "NON-MAGIC", "+1",     "+2",       "+3",          "+4",
      "RADIANT",  "PSYCHIC", "THUNDER"};
  if(index < 0 || index >= kMobResistCount) {
    return nullptr;
  }
  return kNames[index];
}

int lookup_resist_type_index(std::string_view token) {
  if(token.empty()) {
    return -1;
  }
  auto eq_ci = [](std::string_view a, std::string_view b) {
    if(a.size() != b.size()) {
      return false;
    }
    for(std::size_t i = 0; i < a.size(); ++i) {
      const unsigned char ca = static_cast<unsigned char>(a[i]);
      const unsigned char cb = static_cast<unsigned char>(b[i]);
      if(std::toupper(ca) != std::toupper(cb)) {
        return false;
      }
    }
    return true;
  };
  for(int i = 0; i < kMobResistCount; ++i) {
    if(eq_ci(token, resist_type_file_name(i))) {
      return i;
    }
  }
  if(eq_ci(token, "ELEC") || eq_ci(token, "ELECTRICITY")) {
    return 2;
  }
  if(eq_ci(token, "ENERGY")) {
    return 3;
  }
  if(eq_ci(token, "BLUNT")) {
    return 4;
  }
  if(eq_ci(token, "PIERCE")) {
    return 5;
  }
  if(eq_ci(token, "SLASH")) {
    return 6;
  }
  if(eq_ci(token, "DRAIN")) {
    return 9;
  }
  if(eq_ci(token, "NONMAG")) {
    return 13;
  }
  return -1;
}

void write_mob_resistance_overrides(std::ostream& out, const Mobile& mob) {
  if(!mob.has_numeric_resist) {
    return;
  }
  Mobile view = mob;
  clamp_mob_resist_values(view);
  Mobile bits = view;
  mob_resist_bits_from_values(bits);
  Mobile rebuilt;
  rebuilt.immune = bits.immune;
  rebuilt.m_immune = bits.m_immune;
  rebuilt.susc = bits.susc;
  mob_resist_values_from_bits(rebuilt);
  for(int i = 0; i < kMobResistCount; ++i) {
    const int value = view.resist_values[static_cast<std::size_t>(i)];
    if(value == rebuilt.resist_values[static_cast<std::size_t>(i)]) {
      continue;
    }
    out << "R " << resist_type_file_name(i) << ' ' << value << '\n';
  }
}

void preserve_flag_tokens(GameObject& edited, const GameObject& previous) {
  keep_token_if_same(edited.extra_flags, edited.extra_flags_token, previous.extra_flags,
                     previous.extra_flags_token);
  keep_token_if_same(edited.wear_flags, edited.wear_flags_token, previous.wear_flags,
                     previous.wear_flags_token);
  keep_token_if_same(edited.extra_flags2, edited.extra_flags2_token, previous.extra_flags2,
                     previous.extra_flags2_token);
}

namespace {

void exp_table_for_level(int level, int* base, int* phit, int* sab) {
  // Allineato a Server/src/utility.cpp DetermineExp (case 0..59 + default).
  static constexpr int kBase[] = {
      1,      8,      12,     17,     23,     30,     37,     47,     57,     70,
      84,     101,    122,    146,    175,    209,    251,    301,    362,    435,
      524,    632,    762,    919,    1110,   1339,   1617,   1951,   2354,   2838,
      3421,   4120,   4960,   5968,   7175,   8621,   10351,  12422,  14897,  17857,
      21394,  25619,  30666,  36692,  43889,  52482,  62742,  74992,  89618,  107084,
      127942, 150000, 170000, 190000, 210000, 230000, 250000, 275000, 300000, 325000,
  };
  static constexpr int kPhit[] = {
      1,  2,  2,  3,  3,  3,  3,  4,  4,  4,  4,  5,  5,  5,  6,  6,  6,  7,  7,  8,
      8,  9,  9,  10, 10, 11, 12, 12, 13, 14, 15, 16, 17, 18, 19, 21, 22, 23, 25, 26,
      28, 29, 31, 33, 35, 37, 40, 42, 45, 47, 50, 53, 55, 57, 59, 61, 63, 65, 67, 69,
  };
  static constexpr int kSab[] = {
      1,     2,     3,     4,     6,     7,     9,     12,    14,    17,    21,
      25,    30,    36,    44,    52,    63,    75,    90,    109,   131,   158,
      190,   230,   277,   335,   404,   488,   588,   710,   855,   1030,  1240,
      1492,  1794,  2155,  2588,  3105,  3724,  4464,  5348,  6405,  7666,  9173,
      10975, 13121, 15685, 18748, 22405, 26771, 31985, 37500, 42500, 47500, 52500,
      57500, 62500, 68750, 75000, 71250,
  };
  if(level < 0) {
    *base = 1;
    *phit = 1;
    *sab = 1;
    return;
  }
  if(level <= 59) {
    *base = kBase[level];
    *phit = kPhit[level];
    *sab = kSab[level];
    return;
  }
  *base = 350000;
  *phit = 70;
  *sab = 87500;
}

}  // namespace

MobExpEstimate estimate_mob_exp(const Mobile& mob) {
  MobExpEstimate out;
  out.file_value = mob.exp;
  const int level = static_cast<int>(mob.level);

  if(mob.letter == 'S') {
    out.uses_bonus_formula = false;
    out.estimated_xp = mob.exp < 0 ? -mob.exp : mob.exp;
    return out;
  }

  if(mob.exp < 0) {
    out.uses_bonus_formula = false;
    out.estimated_xp = -mob.exp;
    return out;
  }

  out.uses_bonus_formula = true;
  out.bonus_unusually_high = mob.exp > 32;
  int base = 0;
  int phit = 0;
  int sab = 0;
  exp_table_for_level(level, &base, &phit, &sab);
  out.base = base;
  out.phit = phit;
  out.sab = sab;
  // A/N/B/L: max_hit = dice(level, 8) + hit_bonus → media level*4.5 + hit_bonus
  out.estimated_hit = (static_cast<std::int64_t>(level) * 9) / 2 + mob.hit_bonus;
  if(out.estimated_hit < 0) {
    out.estimated_hit = 0;
  }
  out.estimated_xp = base + phit * out.estimated_hit + sab * mob.exp + mob.gold;
  return out;
}

}  // namespace eleutheria
