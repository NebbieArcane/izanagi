#pragma once

#include "eleutheria/types.hpp"

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace eleutheria {

// ---------------------------------------------------------------------------
// Allineamento descrizioni uscite
// ---------------------------------------------------------------------------

struct ExitAlignmentChange {
  std::int64_t from_vnum = 0;
  std::string from_room_name;
  int direction = 0;
  std::int64_t to_vnum = 0;
  std::string old_description;
  std::string new_description;
};

struct ExitAlignmentReport {
  std::size_t exits_checked = 0;
  std::size_t exits_aligned = 0;
  std::size_t exits_already_ok = 0;
  /** Destinazione non presente in QUESTA area (es. uscita verso un'altra area). */
  std::size_t exits_missing_destination = 0;
  std::vector<ExitAlignmentChange> changes;
};

/** True per descrizioni legacy "[003013 (strada commerciale)": vanno lasciate com'e'. */
bool is_legacy_bracket_exit_description(const std::string& exit_description);

/**
 * Sync automatico: solo propagazione di rinomina e normalizzazione degli spazi.
 * Descrizioni vuote, testo libero e forma legacy a parentesi quadre restano intatti.
 */
bool should_auto_sync_exit_description(const std::string& exit_description,
                                       const std::string& destination_name,
                                       const std::string* previous_destination_name = nullptr);

/**
 * Allinea le descrizioni delle uscite (Exit::general_description) al nome della stanza di
 * destinazione, per le sole uscite verso stanze di questa area. Marca dirty le stanze toccate.
 */
ExitAlignmentReport align_all_inbound_exit_descriptions(Area& area);

// ---------------------------------------------------------------------------
// Commenti dei reset .zon
// ---------------------------------------------------------------------------

/**
 * Toglie i vecchi commenti "* M:/O:/E:/G:/P:/D:" basati sul nome e rigenera le note "*!"
 * in coda ai comandi M/O/E/G/P/D usando i nomi correnti di mob/oggetti/stanze di area.
 * Se un nome non e' in area e la riga ha gia' una nota, la nota resta com'e'
 * (potrebbe riferirsi a un'altra area). Ritorna true se la zona e' cambiata.
 */
bool sync_zone_reset_comments(Zone& zone, const Area& area);

/** Come sopra per ogni zona dell'area; marca dirty_zones/dirty. */
bool sync_all_zone_reset_comments(Area& area);

// ---------------------------------------------------------------------------
// Vnum duplicati nel workspace
// ---------------------------------------------------------------------------

struct DuplicateVnumHit {
  std::int64_t vnum = 0;
  std::string area_folder;
  std::string kind;  // "mob" | "obj"
};

struct DuplicateVnumReport {
  std::vector<DuplicateVnumHit> mobiles;
  std::vector<DuplicateVnumHit> objects;
  bool empty() const { return mobiles.empty() && objects.empty(); }
};

/**
 * Scansiona .mob e .obj di tutte le aree del workspace e restituisce una riga per ogni
 * occorrenza di un vnum usato piu' volte (tra aree diverse o dentro lo stesso file).
 */
DuplicateVnumReport find_workspace_duplicate_entity_vnums(
    const std::filesystem::path& workspace_root);

}  // namespace eleutheria
