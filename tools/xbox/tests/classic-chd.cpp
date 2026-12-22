// SPDX-License-Identifier: GPL-3.0-or-later
// RetroAchievements' reader of compressed discs (classic_chd_reader.*): the tracks a .chd's metadata
// describes, and, given a disc as .cue and as .chd (classic-chd <game.cue> <game.chd> <console>),
// the same hash from both.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include "jadyx/classic/classic_chd_reader.h"
extern "C" {
#include "rc_hash.h"
}

using namespace Jadyx::Classic;
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #x); return 1; } } while (0)

int main(int argc, char** argv) {
    // A PlayStation disc: its data track, then two audio tracks, padded to four frames each in the file.
    const auto cd = ChdTracks({"TRACK:1 TYPE:MODE2_RAW SUBTYPE:NONE FRAMES:1001 PREGAP:0 PGTYPE:MODE1 PGSUB:RW POSTGAP:0",
                               "TRACK:2 TYPE:AUDIO SUBTYPE:NONE FRAMES:500 PREGAP:150 PGTYPE:VAUDIO PGSUB:RW POSTGAP:0",
                               "TRACK:3 TYPE:AUDIO SUBTYPE:NONE FRAMES:300 PREGAP:0 PGTYPE:MODE1 PGSUB:RW POSTGAP:0"}, false);
    CHECK(cd.size() == 3 && cd[0].header == 24 && cd[0].data == 2048 && cd[0].first_sector == 0 && cd[0].chd_frame == 0);
    CHECK(cd[1].audio && cd[1].chd_frame == 1004 + 150 && cd[1].frames == 350 && cd[1].first_sector == 1001 && cd[2].chd_frame == 1504);
    CHECK(PickTrack(cd, RC_HASH_CDTRACK_FIRST_DATA, false) == &cd[0] && PickTrack(cd, RC_HASH_CDTRACK_LAST, false) == &cd[2]);
    CHECK(PickTrack(cd, RC_HASH_CDTRACK_LARGEST, false) == &cd[0] && PickTrack(cd, 2, false) == &cd[1] && !PickTrack(cd, 9, false));
    CHECK(!PickTrack(cd, RC_HASH_CDTRACK_FIRST_OF_SECOND_SESSION, false));
    // A Dreamcast GD-ROM: the high density area's track 3 starts at sector 45000.
    const auto gd = ChdTracks({"TRACK:1 TYPE:MODE1_RAW SUBTYPE:NONE FRAMES:300 PAD:0 PREGAP:0 PGTYPE:MODE1 PGSUB:NONE POSTGAP:0",
                               "TRACK:2 TYPE:AUDIO SUBTYPE:NONE FRAMES:750 PAD:2 PREGAP:150 PGTYPE:AUDIO PGSUB:NONE POSTGAP:0",
                               "TRACK:3 TYPE:MODE1_RAW SUBTYPE:NONE FRAMES:500000 PAD:0 PREGAP:0 PGTYPE:MODE1 PGSUB:NONE POSTGAP:0"}, true);
    CHECK(gd.size() == 3 && gd[2].first_sector == 45000 && gd[2].header == 16 && gd[2].chd_frame == 300 + 752);
    CHECK(PickTrack(gd, RC_HASH_CDTRACK_FIRST_OF_SECOND_SESSION, true) == &gd[2] && PickTrack(gd, 3, true) == &gd[2]);
    if (argc < 4) { std::puts("classic chd: ok (no discs given)"); return 0; }
    UseClassicDiscReader();
    char from_cue[33]{}, from_chd[33]{};
    const auto console = static_cast<uint32_t>(std::atoi(argv[3]));
    CHECK(rc_hash_generate_from_file(from_cue, console, argv[1]));
    CHECK(rc_hash_generate_from_file(from_chd, console, argv[2]));
    std::printf("cue %s\nchd %s\n", from_cue, from_chd);
    CHECK(std::strcmp(from_cue, from_chd) == 0);
    std::puts("classic chd: ok");
    return 0;
}
