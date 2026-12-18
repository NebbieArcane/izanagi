#include "eleutheria/wld_format.hpp"

#include "eleutheria/token_io.hpp"

#include <cctype>
#include <sstream>

namespace eleutheria {
namespace {

// Costanti allineate a area_io.cpp.
constexpr std::int64_t kTunnelFlag = 1LL << 8;
constexpr std::int64_t kSectWaterNoSwim = 7;
constexpr std::int64_t kSectUnderwater = 9;
constexpr std::int64_t kTeleCount = 2;

void trim_inplace(std::string* text) {
  while(!text->empty() &&
        (text->back() == ' ' || text->back() == '\t' || text->back() == '\r')) {
    text->pop_back();
  }
  std::size_t start = 0;
  while(start < text->size() &&
        ((*text)[start] == ' ' || (*text)[start] == '\t')) {
    ++start;
  }
  if(start > 0) {
    text->erase(0, start);
  }
}

bool parse_flags_line_into(const std::string& line, Room* out) {
  try {
    TokenReader r(line + '\n');
    out->zone_hint = r.read_number();
    out->room_flags = r.read_flag(&out->room_flags_token);
    std::int64_t sector = r.read_number();
    out->has_teleport = false;
    out->has_river = false;
    out->has_tunnel_limit = false;
    out->tele_cnt = 0;
    if(sector == -1) {
      out->has_teleport = true;
      out->tele_time = r.read_number();
      out->tele_targ = r.read_number();
      out->tele_mask = r.read_flag(&out->tele_mask_token);
      if(out->tele_mask & kTeleCount) {
        out->tele_cnt = r.read_number();
      }
      sector = r.read_number();
    }
    out->sector_type = sector;
    if(sector == kSectWaterNoSwim || sector == kSectUnderwater) {
      std::int64_t a = 0;
      if(r.try_read_number_same_line(&a)) {
        out->river_speed = a;
        std::int64_t b = 0;
        if(r.try_read_number_same_line(&b)) {
          out->river_dir = b;
        }
        out->has_river = true;
      }
    }
    if(out->room_flags & kTunnelFlag) {
      out->has_tunnel_limit = true;
      out->moblim = 1;
      std::int64_t lim = 0;
      if(r.try_read_number_same_line(&lim)) {
        out->moblim = lim < 1 ? 1 : lim;
      }
    }
    return true;
  } catch(...) {
    return false;
  }
}

bool parse_exit_data_line_into(const std::string& line, Exit* out) {
  try {
    TokenReader r(line + '\n');
    out->exit_info = r.read_flag(&out->exit_info_token);
    out->key = r.read_number();
    out->to_room = r.read_number();
    out->has_open_cmd = false;
    out->open_cmd = -1;
    std::int64_t trailing = 0;
    if(r.try_read_number_same_line(&trailing)) {
      out->open_cmd = trailing;
      out->has_open_cmd = true;
    }
    return true;
  } catch(...) {
    return false;
  }
}

}  // namespace

bool room_flags_line_matches(const Room& room) {
  if(room.flags_line_raw.empty()) {
    return false;
  }
  Room parsed;
  if(!parse_flags_line_into(room.flags_line_raw, &parsed)) {
    return false;
  }
  if(parsed.zone_hint != room.zone_hint || parsed.room_flags != room.room_flags ||
     parsed.sector_type != room.sector_type || parsed.has_teleport != room.has_teleport ||
     parsed.has_river != room.has_river || parsed.has_tunnel_limit != room.has_tunnel_limit) {
    return false;
  }
  if(parsed.has_teleport) {
    if(parsed.tele_time != room.tele_time || parsed.tele_targ != room.tele_targ ||
       parsed.tele_mask != room.tele_mask || parsed.tele_cnt != room.tele_cnt) {
      return false;
    }
  }
  if(parsed.has_river) {
    if(parsed.river_speed != room.river_speed || parsed.river_dir != room.river_dir) {
      return false;
    }
  }
  if(parsed.has_tunnel_limit && parsed.moblim != room.moblim) {
    return false;
  }
  return true;
}

bool exit_data_line_matches(const Exit& exit) {
  if(exit.data_line_raw.empty()) {
    return false;
  }
  Exit parsed;
  if(!parse_exit_data_line_into(exit.data_line_raw, &parsed)) {
    return false;
  }
  return parsed.exit_info == exit.exit_info && parsed.key == exit.key &&
         parsed.to_room == exit.to_room && parsed.has_open_cmd == exit.has_open_cmd &&
         (!exit.has_open_cmd || parsed.open_cmd == exit.open_cmd);
}

void write_room_flags_line(std::ostream& out, const Room& room) {
  if(room_flags_line_matches(room)) {
    std::string raw = room.flags_line_raw;
    trim_inplace(&raw);
    out << raw << '\n';
    return;
  }
  out << room.zone_hint << ' '
      << format_flag_bits_for_file(static_cast<std::uint64_t>(room.room_flags),
                                   room.room_flags_token)
      << ' ';
  if(room.has_teleport) {
    out << "-1 " << room.tele_time << ' ' << room.tele_targ << ' '
        << format_flag_bits_for_file(static_cast<std::uint64_t>(room.tele_mask),
                                     room.tele_mask_token);
    if(room.tele_mask & kTeleCount) {
      out << ' ' << room.tele_cnt;
    }
    out << ' ' << room.sector_type;
  } else {
    out << room.sector_type;
  }
  if(room.has_river) {
    out << ' ' << room.river_speed << ' ' << room.river_dir;
  }
  if(room.has_tunnel_limit) {
    out << ' ' << room.moblim;
  }
  out << " \n";
}

void write_exit_data_line(std::ostream& out, const Exit& exit) {
  if(exit_data_line_matches(exit)) {
    std::string raw = exit.data_line_raw;
    trim_inplace(&raw);
    out << raw << '\n';
    return;
  }
  out << format_flag_bits_for_file(static_cast<std::uint64_t>(exit.exit_info),
                                   exit.exit_info_token)
      << ' ' << exit.key << ' ' << exit.to_room;
  if(exit.has_open_cmd) {
    out << ' ' << exit.open_cmd;
  }
  out << '\n';
}

}  // namespace eleutheria
