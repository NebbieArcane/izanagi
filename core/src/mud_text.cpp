#include "eleutheria/mud_text.hpp"

#include <cstdint>

namespace eleutheria {

namespace {

bool is_mud_ascii_byte(unsigned char byte) {
    return byte == '\t' || byte == '\n' || byte == '\r' || (byte >= 0x20 && byte <= 0x7E);
}

bool decode_utf8_codepoint(const std::string& text, std::size_t& index, char32_t& codepoint) {
    if (index >= text.size()) {
        return false;
    }

    const unsigned char first = static_cast<unsigned char>(text[index]);
    if (first < 0x80) {
        codepoint = first;
        ++index;
        return true;
    }

    std::size_t extra = 0;
    if ((first & 0xE0) == 0xC0) {
        extra = 1;
        codepoint = first & 0x1F;
    } else if ((first & 0xF0) == 0xE0) {
        extra = 2;
        codepoint = first & 0x0F;
    } else if ((first & 0xF8) == 0xF0) {
        extra = 3;
        codepoint = first & 0x07;
    } else {
        codepoint = first;
        ++index;
        return true;
    }

    if (index + extra >= text.size()) {
        codepoint = first;
        ++index;
        return true;
    }

    for (std::size_t i = 1; i <= extra; ++i) {
        const unsigned char next = static_cast<unsigned char>(text[index + i]);
        if ((next & 0xC0) != 0x80) {
            codepoint = first;
            ++index;
            return true;
        }
        codepoint = (codepoint << 6) | (next & 0x3F);
    }

    index += extra + 1;
    return true;
}

void append_ascii(std::string& out, char byte) {
    out.push_back(byte);
}

const char* transliterate_codepoint(char32_t codepoint) {
    switch (codepoint) {
    case U'\u00E0':  // à
    case U'\u00E1':  // á
    case U'\u00E2':  // â
    case U'\u00E4':  // ä
    case U'\u00E3':  // ã
        return "a'";
    case U'\u00C0':  // À
    case U'\u00C1':  // Á
    case U'\u00C2':  // Â
    case U'\u00C4':  // Ä
    case U'\u00C3':  // Ã
        return "A'";
    case U'\u00E8':  // è
    case U'\u00E9':  // é
    case U'\u00EA':  // ê
    case U'\u00EB':  // ë
        return "e'";
    case U'\u00C8':  // È
    case U'\u00C9':  // É
    case U'\u00CA':  // Ê
    case U'\u00CB':  // Ë
        return "E'";
    case U'\u00EC':  // ì
    case U'\u00ED':  // í
    case U'\u00EE':  // î
    case U'\u00EF':  // ï
        return "i'";
    case U'\u00CC':  // Ì
    case U'\u00CD':  // Í
    case U'\u00CE':  // Î
    case U'\u00CF':  // Ï
        return "I'";
    case U'\u00F2':  // ò
    case U'\u00F3':  // ó
    case U'\u00F4':  // ô
    case U'\u00F6':  // ö
    case U'\u00F5':  // õ
        return "o'";
    case U'\u00D2':  // Ò
    case U'\u00D3':  // Ó
    case U'\u00D4':  // Ô
    case U'\u00D6':  // Ö
    case U'\u00D5':  // Õ
        return "O'";
    case U'\u00F9':  // ù
    case U'\u00FA':  // ú
    case U'\u00FB':  // û
    case U'\u00FC':  // ü
        return "u'";
    case U'\u00D9':  // Ù
    case U'\u00DA':  // Ú
    case U'\u00DB':  // Û
    case U'\u00DC':  // Ü
        return "U'";
    // Typographic / "smart" apostrophes and lookalikes → ASCII apostrophe.
    case U'\u2018': // ‘
    case U'\u2019': // ’
    case U'\u201A': // ‚
    case U'\u201B': // ‛
    case U'\u2032': // ′
    case U'\u00B4': // ´
    case U'\u02B9': // ʹ
    case U'\u02BC': // ʼ
        return "'";
    case U'\u00A0': // NBSP
        return " ";
    default:
        return nullptr;
    }
}

} // namespace

bool is_mud_ascii_text(const std::string& text) {
    for (unsigned char byte : text) {
        if (!is_mud_ascii_byte(byte)) {
            return false;
        }
    }
    return true;
}

std::size_t count_non_mud_ascii_chars(const std::string& text) {
    std::size_t count = 0;
    for (std::size_t index = 0; index < text.size();) {
        char32_t codepoint = 0;
        const std::size_t before = index;
        if (!decode_utf8_codepoint(text, index, codepoint)) {
            break;
        }
        if (codepoint <= 0x7F) {
            if (!is_mud_ascii_byte(static_cast<unsigned char>(codepoint))) {
                ++count;
            }
            continue;
        }
        ++count;
        if (index <= before) {
            ++index;
        }
    }
    return count;
}

std::string transliterate_italian_accents_to_apostrophe(const std::string& utf8) {
    std::string out;
    out.reserve(utf8.size());

    for (std::size_t index = 0; index < utf8.size();) {
        const std::size_t before = index;
        char32_t codepoint = 0;
        if (!decode_utf8_codepoint(utf8, index, codepoint)) {
            break;
        }

        if (const char* replacement = transliterate_codepoint(codepoint)) {
            out.append(replacement);
            continue;
        }

        if (codepoint <= 0x7F) {
            append_ascii(out, static_cast<char>(codepoint));
            continue;
        }

        out.append(utf8.substr(before, index - before));
    }

    return out;
}

} // namespace eleutheria
