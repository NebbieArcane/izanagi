#pragma once

#include "eleutheria/types.hpp"

#include <string>
#include <string_view>
#include <unordered_set>
#include <vector>

namespace eleutheria {

struct WorkspaceEntityIndex;

struct ValidationIssue {
  enum class Severity { Info, Warning, Error };
  Severity severity = Severity::Warning;
  std::string kind;   // room/mob/obj/zone/shop/spe
  std::int64_t vnum = -1;
  std::string message;
};

struct ValidationReport {
  std::vector<ValidationIssue> issues;

  std::size_t error_count() const;
  std::size_t warning_count() const;
  std::size_t info_count() const;
  bool ok() const { return error_count() == 0; }
};

struct ValidationOptions {
  int max_line_length = 0;
  /** Nomi special proc extra ammessi (oltre a quelli gia' presenti nell'area). */
  std::unordered_set<std::string> known_special_procs;
};

/** Se index != nullptr distingue vnum in altra area workspace vs placeholder. */
std::vector<ValidationIssue> validate_area(const Area& area,
                                           const WorkspaceEntityIndex* index = nullptr,
                                           const ValidationOptions& options = {});
ValidationReport validate_area_report(const Area& area,
                                      const WorkspaceEntityIndex* index = nullptr,
                                      const ValidationOptions& options = {});

/** Rimuove $cNNNN e simili per liste UI su una sola riga. */
std::string strip_mud_colors(std::string_view text);

std::string room_list_label(const Room& room);
std::string mob_list_label(const Mobile& mob);
std::string obj_list_label(const GameObject& obj);
std::string zone_list_label(const Zone& zone);

Zone* zone_for_room(Area& area, std::int64_t room_vnum);
const Zone* zone_for_room(const Area& area, std::int64_t room_vnum);

/** Se i bit non sono cambiati, riusa lo spelling originale (1|2|4 vs 7). */
void preserve_flag_tokens(Room& edited, const Room& previous);
void preserve_flag_tokens(Mobile& edited, const Mobile& previous);
void preserve_flag_tokens(GameObject& edited, const GameObject& previous);

/**
 * Stima XP al load come Server DetermineExp + gold (tipi A/N/B/L con exp >= 0).
 * Per exp < 0 o tipo S: XP assoluto = |exp| (senza formula).
 */
struct MobExpEstimate {
  bool uses_bonus_formula = false;
  std::int64_t file_value = 0;
  std::int64_t estimated_hit = 0;
  std::int64_t base = 0;
  std::int64_t phit = 0;
  std::int64_t sab = 0;
  std::int64_t estimated_xp = 0;
  bool bonus_unusually_high = false;  // > 32 come warning medit
};

MobExpEstimate estimate_mob_exp(const Mobile& mob);

}  // namespace eleutheria
