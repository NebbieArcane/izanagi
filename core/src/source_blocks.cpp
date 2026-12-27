#include "eleutheria/source_blocks.hpp"

#include "eleutheria/token_io.hpp"
#include "eleutheria/wld_format.hpp"
#include "eleutheria/world.hpp"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <iterator>
#include <sstream>

namespace eleutheria {
namespace {

bool is_line_start_hash(const std::string& content, std::size_t index) {
  if(index >= content.size() || content[index] != '#') {
    return false;
  }
  if(index == 0) {
    return true;
  }
  return content[index - 1] == '\n' || content[index - 1] == '\r';
}

std::optional<std::int64_t> parse_hash_vnum_at(const std::string& content, std::size_t hash_index) {
  std::size_t i = hash_index + 1;
  if(i >= content.size() || !std::isdigit(static_cast<unsigned char>(content[i]))) {
    return std::nullopt;
  }
  std::int64_t vnum = 0;
  while(i < content.size() && std::isdigit(static_cast<unsigned char>(content[i]))) {
    vnum = vnum * 10 + (content[i] - '0');
    ++i;
  }
  if(vnum <= 0) {
    return std::nullopt;
  }
  return vnum;
}

bool is_zone_terminator_vnum(std::int64_t vnum) {
  return vnum >= 900 && vnum <= 999;
}

std::string ensure_trailing_newline(std::string text) {
  while(!text.empty() && (text.back() == '\n' || text.back() == '\r')) {
    text.pop_back();
  }
  if(!text.empty()) {
    text.push_back('\n');
  }
  return text;
}

}  // namespace

std::optional<FileSourceBlocks> capture_vnum_hash_text(const std::string& content) {
  struct Hit {
    std::int64_t vnum = 0;
    std::size_t start = 0;
    std::size_t end = 0;
  };
  std::vector<Hit> hits;

  for(std::size_t i = 0; i < content.size();) {
    if(!is_line_start_hash(content, i)) {
      ++i;
      continue;
    }
    const auto vnum = parse_hash_vnum_at(content, i);
    if(!vnum || is_zone_terminator_vnum(*vnum)) {
      ++i;
      continue;
    }
    std::size_t next = i + 1;
    while(next < content.size()) {
      if(is_line_start_hash(content, next) && parse_hash_vnum_at(content, next)) {
        break;
      }
      ++next;
    }
    hits.push_back(Hit{*vnum, i, next});
    i = next;
  }

  if(hits.empty()) {
    return std::nullopt;
  }

  FileSourceBlocks result;
  result.valid = true;
  result.prefix = content.substr(0, hits.front().start);
  result.trailer = content.substr(hits.back().end);
  for(const auto& hit : hits) {
    result.order.push_back(hit.vnum);
    result.blocks[hit.vnum] = content.substr(hit.start, hit.end - hit.start);
  }
  return result;
}

std::optional<FileSourceBlocks> capture_vnum_hash_file(const std::filesystem::path& path) {
  std::ifstream in(path, std::ios::binary);
  if(!in) {
    return std::nullopt;
  }
  const std::string content((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
  return capture_vnum_hash_text(content);
}

std::string format_room_block(const Room& room) {
  std::ostringstream out;
  out << '#' << room.vnum << '\n';
  write_tilde_string(out, room.name);
  write_tilde_block(out, room.description);
  write_room_flags_line(out, room);
  for(int d = 0; d < kMaxExits; ++d) {
    const Exit& ex = room.exits[static_cast<std::size_t>(d)];
    if(!ex.present) {
      continue;
    }
    out << 'D' << d << '\n';
    write_tilde_block(out, ex.general_description);
    write_tilde_string(out, ex.keyword);
    write_exit_data_line(out, ex);
  }
  for(const auto& ed : room.extras) {
    out << "E\n";
    write_tilde_string(out, ed.keywords);
    write_tilde_block(out, ed.description);
  }
  if(room.has_bright) {
    out << "L\n";
    write_tilde_block(out, room.bright_night);
    write_tilde_block(out, room.bright_day);
  }
  out << "S\n";
  return ensure_trailing_newline(out.str());
}

std::string format_mobile_block(const Mobile& mob) {
  Mobile written = mob;
  if(written.has_numeric_resist) {
    mob_resist_bits_from_values(written);
  }
  std::ostringstream out;
  out << '#' << written.vnum << '\n';
  write_tilde_string(out, written.name);
  write_tilde_string(out, written.short_descr);
  write_tilde_block(out, written.long_descr);
  write_tilde_block(out, written.description);
  out << format_flag_bits_for_file(static_cast<std::uint64_t>(written.act), written.act_token) << ' '
      << format_flag_bits_for_file(static_cast<std::uint64_t>(written.affected_by),
                                   written.affected_by_token)
      << ' ' << written.alignment << ' ' << written.letter;
  if(written.letter == 'A' || written.letter == 'B' || written.letter == 'L') {
    out << ' ' << static_cast<int>(written.mult_att);
  }
  out << '\n';
  if(written.letter == 'S') {
    out << written.level << ' ' << written.thac0 << ' ' << written.armor << ' ' << written.hit_dice_n
        << 'd' << written.hit_dice_s << '+' << written.hit_dice_b << '\n';
    out << written.dam_dice_n << 'd' << written.dam_dice_s << '+' << written.dam_bonus << '\n';
  } else {
    out << written.level << ' ' << written.thac0 << ' ' << written.armor << ' ' << written.hit_bonus
        << ' ' << written.dam_dice_n << 'd' << written.dam_dice_s << '+' << written.dam_bonus
        << '\n';
  }
  if(written.gold_exp_race_form) {
    out << "-1 " << written.gold << ' ' << written.exp << ' ' << written.race;
  } else {
    out << written.gold << ' ' << written.exp;
  }
  if(written.has_spellpower) {
    out << ' ' << written.spellpower;
  }
  out << '\n';
  out << written.position << ' ' << written.default_pos << ' ';
  if(written.has_immunities) {
    out << (written.sex + 3) << ' '
        << format_flag_bits_for_file(static_cast<std::uint64_t>(written.immune), written.immune_token)
        << ' '
        << format_flag_bits_for_file(static_cast<std::uint64_t>(written.m_immune),
                                     written.m_immune_token)
        << ' '
        << format_flag_bits_for_file(static_cast<std::uint64_t>(written.susc), written.susc_token);
  } else {
    out << written.sex;
  }
  out << '\n';
  if(written.letter == 'L') {
    write_tilde_block(out, written.sounds);
    write_tilde_block(out, written.distant_sounds);
  }
  write_mob_resistance_overrides(out, written);
  return ensure_trailing_newline(out.str());
}

std::string format_object_block(const GameObject& obj) {
  std::ostringstream out;
  out << '#' << obj.vnum << '\n';
  write_tilde_string(out, obj.name);
  write_tilde_string(out, obj.short_description);
  write_tilde_string(out, obj.description);
  write_tilde_string(out, obj.action_description);
  out << obj.type_flag << ' '
      << format_flag_bits_for_file(static_cast<std::uint64_t>(obj.extra_flags), obj.extra_flags_token)
      << ' '
      << format_flag_bits_for_file(static_cast<std::uint64_t>(obj.wear_flags), obj.wear_flags_token)
      << '\n';
  out << obj.value[0] << ' ' << obj.value[1] << ' ' << obj.value[2] << ' ' << obj.value[3] << " \n";
  out << obj.weight << ' ' << obj.cost << ' ' << obj.cost_per_day << '\n';
  for(const auto& ed : obj.extras) {
    out << "E\n";
    write_tilde_string(out, ed.keywords);
    write_tilde_paragraph(out, ed.description);
  }
  for(const auto& aff : obj.affects) {
    out << "A\n" << aff.location << ' ' << aff.modifier << '\n';
  }
  if(obj.has_extra_flags2 || obj.extra_flags2 != 0) {
    out << "F\n"
        << format_flag_bits_for_file(static_cast<std::uint64_t>(obj.extra_flags2),
                                     obj.extra_flags2_token)
        << '\n';
  }
  if(obj.has_forbidden) {
    out << "P\n";
    write_tilde_string(out, obj.forbidden_to_char);
    write_tilde_string(out, obj.forbidden_to_room);
  }
  return ensure_trailing_newline(out.str());
}

std::string format_zone_block(const Zone& zone) {
  std::ostringstream out;
  out << '#' << zone.number << '\n';
  write_tilde_string(out, zone.name);
  out << zone.top << ' ' << zone.lifespan << ' ' << zone.reset_mode << '\n';
  for(const auto& cmd : zone.commands) {
    if(cmd.is_comment) {
      out << cmd.raw_line << '\n';
      continue;
    }
    out << cmd.command << ' ' << cmd.if_flag << ' ' << cmd.arg1 << ' ' << cmd.arg2;
    if(cmd.arg3 != -1 || cmd.arg4 != 0) {
      out << ' ' << cmd.arg3;
    }
    if(cmd.arg4 != 0) {
      out << ' ' << cmd.arg4;
    }
    if(!cmd.comment.empty()) {
      if(cmd.comment[0] != ' ') {
        out << "  ";  // il parser toglie gli spazi prima del commento: rimettili
      }
      out << cmd.comment;
    }
    out << '\n';
  }
  out << "S\n";
  return ensure_trailing_newline(out.str());
}

std::string build_preserved_hash_file(
    const FileSourceBlocks& sources,
    const std::unordered_set<std::int64_t>& dirty_vnums,
    const std::unordered_map<std::int64_t, std::string>& formatted_dirty_or_new,
    const std::vector<std::int64_t>& living_vnums_sorted) {
  std::ostringstream body;
  body << sources.prefix;

  std::unordered_set<std::int64_t> living(living_vnums_sorted.begin(), living_vnums_sorted.end());
  std::unordered_set<std::int64_t> emitted;

  auto append_block = [&](const std::string& block) {
    const std::string so_far = body.str();
    if(!so_far.empty() && so_far.back() != '\n' && !block.empty()) {
      body << '\n';
    }
    body << block;
  };

  for(const std::int64_t vnum : sources.order) {
    if(!living.count(vnum)) {
      continue;
    }
    emitted.insert(vnum);
    const bool dirty = dirty_vnums.count(vnum) != 0;
    if(!dirty) {
      const auto it = sources.blocks.find(vnum);
      if(it != sources.blocks.end()) {
        append_block(it->second);
        continue;
      }
    }
    const auto fit = formatted_dirty_or_new.find(vnum);
    if(fit != formatted_dirty_or_new.end()) {
      append_block(fit->second);
    }
  }

  for(const std::int64_t vnum : living_vnums_sorted) {
    if(emitted.count(vnum)) {
      continue;
    }
    const auto fit = formatted_dirty_or_new.find(vnum);
    if(fit != formatted_dirty_or_new.end()) {
      append_block(fit->second);
    }
  }

  body << sources.trailer;
  return body.str();
}

void refresh_source_blocks_after_save(FileSourceBlocks* sources,
                                      std::unordered_set<std::int64_t>* dirty,
                                      const std::unordered_map<std::int64_t, std::string>& written_blocks,
                                      const std::vector<std::int64_t>& living_vnums_sorted) {
  if(sources == nullptr) {
    return;
  }
  FileSourceBlocks next;
  next.valid = true;
  next.prefix = sources->prefix;
  next.trailer = sources->trailer;

  std::unordered_set<std::int64_t> living(living_vnums_sorted.begin(), living_vnums_sorted.end());
  for(const std::int64_t vnum : sources->order) {
    if(!living.count(vnum)) {
      continue;
    }
    next.order.push_back(vnum);
    if(dirty != nullptr && dirty->count(vnum) && written_blocks.count(vnum)) {
      next.blocks[vnum] = written_blocks.at(vnum);
    } else if(sources->blocks.count(vnum)) {
      next.blocks[vnum] = sources->blocks.at(vnum);
    } else if(written_blocks.count(vnum)) {
      next.blocks[vnum] = written_blocks.at(vnum);
    }
  }
  for(const std::int64_t vnum : living_vnums_sorted) {
    if(std::find(next.order.begin(), next.order.end(), vnum) != next.order.end()) {
      continue;
    }
    next.order.push_back(vnum);
    if(written_blocks.count(vnum)) {
      next.blocks[vnum] = written_blocks.at(vnum);
    }
  }

  *sources = std::move(next);
  if(dirty != nullptr) {
    dirty->clear();
  }
}

}  // namespace eleutheria
