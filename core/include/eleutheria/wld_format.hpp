#pragma once

#include "eleutheria/types.hpp"

#include <ostream>
#include <string>

namespace eleutheria {

/** True se flags_line_raw descrive ancora zone/flags/sector/tele/river/tunnel della room. */
bool room_flags_line_matches(const Room& room);
/** True se data_line_raw descrive ancora flag/key/to[/open_cmd] dell'uscita. */
bool exit_data_line_matches(const Exit& exit);

void write_room_flags_line(std::ostream& out, const Room& room);
void write_exit_data_line(std::ostream& out, const Exit& exit);

}  // namespace eleutheria
