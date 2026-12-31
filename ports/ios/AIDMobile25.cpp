#include "AIDMobile25.h"
#include "AIDPrefix23.hpp"
#include <cstring>

#if defined(__APPLE__)
#include <TargetConditionals.h>
#include <os/proc.h>
uint64_t aid25_ios_headroom(void) {
#if TARGET_OS_SIMULATOR
    // Simulator does not implement the keyboard extension memory limit.
    return UINT64_MAX;
#else
    return os_proc_available_memory();
#endif
}
#endif

int aid25_ios_prefix(const void *table, size_t bytes, uint16_t last_han,
                     const char *pin, uint16_t word[2], char spelling[16]) try {
    if (!table || bytes != 1187740 || !pin || !word || !spelling) return 0;
    aid_prefix23::Slot slot({table, bytes});
    aid_prefix23::Text previous;
    if (last_han >= 0x4e00 && last_han <= 0x9fff) previous.push_back(last_han);
    const auto offer = slot.suggest(previous, pin, {}, {});
    // The caller owns the displayed strip and checks duplicates at presentation.
    if (offer.word.size() != 2 || offer.spelling.size() >= 16 ||
        offer.spelling.size() <= std::strlen(pin) || offer.spelling.compare(0, std::strlen(pin), pin)) return 0;
    word[0] = offer.word[0];
    word[1] = offer.word[1];
    std::memcpy(spelling, offer.spelling.c_str(), offer.spelling.size() + 1);
    return 1;
} catch (...) { return 0; }
