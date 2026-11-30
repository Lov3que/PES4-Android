// The match's pace, a percentage of the title's (game::Opt().speed_percent, 10 to 200, 100 the title's own, the
// default 90). It is read each frame, so the settings panel's slider changes it during play.
//
// PES 4 (default.xbe, title 4B4E0022). PES5's pace, ported: each function and address below was found in PES 4 by its
// bytes and its place in the call graph, not copied. PES5's, for the same thing: main loop sub_00018370, pad poll
// sub_00026F30 (in sub_0001EE10), state handler sub_00026420, state 0x949B40, hold 0x949B74, director sub_00394DB0,
// scene 0x9AD3E0, play scene sub_00324900. PES 4's main loop reads the same two flags around the same two calls, its
// state handler switches on the same 0x65 states, and its director runs the play scene from scenes 2 and 3 as PES5's.
//
// The title's main loop, sub_000128B0, is one fixed step a frame: the pads are polled (sub_000265C0, whose
// sub_00026F30 reads them), the game state's handler runs (sub_00026420), the frame is drawn and swapped. No clock is
// read between the frames and the step has no size to scale, so the pace is the steps a second, and the frame rate
// is the host's. Slowing the match is running fewer steps than frames: on a frame that leaves its step out, the
// frame is drawn again from the state the last step left. Nothing is repeated, so no input, sound or event is done
// twice, and no Xbox clock is touched. The frame rate stays the host's; the cost is a frame drawn twice, a hold of
// one frame every 100 / (100 - percent) frames, which at 90% and 60 a second is six times a second. Speeding it is
// running more: the extra steps of a frame are each a poll and a step, as the title would have run them on frames of
// their own, and the frame is drawn once from the last; the cost is their CPU time, and a frame that can't afford it
// runs late. The pace never reaches 0: 10% is the least, which still polls the pads six times a second.
//
// The poll is left out with the step, not kept. The pad reader (sub_0029E220, behind the poll's jmp; PES5's
// sub_0030FE70 and its sub_0030F9D0) works out each pad's pressed and released buttons from the poll before it,
// so a poll whose step didn't follow
// would eat the press that came with it. Left out together, the next poll sees the press against the last poll the
// step saw: only a tap that begins and ends between two polls, at most two frames apart, can be missed.
//
// Only the match's play is slowed. The camera director (sub_0031FE90) picks a scene by the byte at 0x9F6460, and
// scenes 2 and 3 are the ones that run the play scene (sub_00324900) themselves; the restarts and set pieces, the
// replays' cameras (which go through sub_00323470) and the cut scenes are other scenes, and the menus and videos
// never run the director. The scene byte is kept after the director stops, so a play scene must also have run in the
// last few frames. speed_gate = 1 slows every state instead, to try the pace where the scenes don't tell.
//
// The log has a line at each change of the game's state (0x99DAE0) and every few seconds, to see the states and the
// scenes a match runs in.
#include <algorithm>
#include <cstdint>
#include <iterator>

#include "common/options.h"
#include "core/log.h"
#include "kernel/kernel.h"
#include "xdk/hle.h"

using namespace kernel;

namespace {

constexpr uint32_t kState = 0x99DAE0;  // the game's state, a dword (PES5: 0x949B40)
constexpr uint32_t kScene = 0x9F6460;  // the camera director's scene, a byte (PES5: 0x9AD3E0)
constexpr uint64_t kGrace = 3;         // frames after a play scene that are still play
constexpr uint32_t kMinPercent = 10, kMaxPercent = 200;
constexpr uint32_t kHeld = 0x99DB14;   // a byte: the title is holding its step (PES5: 0x949B74)
constexpr uint8_t kPlayScenes[] = {2, 3};  // the director scenes that run the play scene
constexpr uint64_t kReport = 600;      // frames between the log's lines

uint64_t g_frame = 0;         // main loop turns, counted where the pads are polled
uint64_t g_play = 0;          // the frame a play scene last ran in, 0 before the first
uint32_t g_owed = 0;          // steps owed, in hundredths of a step
bool g_skip = false;          // this frame's step is left out
uint32_t g_extra = 0;         // steps this frame runs beyond its one
uint32_t g_state = ~0u;       // the state last seen, for the log
uint64_t g_skipped = 0;       // frames whose step was left out
uint64_t g_play_frames = 0;   // frames a play scene ran in
uint64_t g_slow_frames = 0;   // frames the pace applied to
uint64_t g_extra_steps = 0;   // steps run beyond a frame's one

bool PlayScene() {
    const uint8_t scene = G<uint8_t>(kScene);
    return std::find(std::begin(kPlayScenes), std::end(kPlayScenes), scene) != std::end(kPlayScenes);
}

bool InPlay() {
    if (game::Opt().speed_gate == 1) return true;
    return g_play && g_frame - g_play <= kGrace && PlayScene();  // else the director isn't running a play scene
}

void Report() {
    const uint32_t state = R32(kState);
    const unsigned scene = G<uint8_t>(kScene);
    if (state != g_state) {
        LOGI("speed: state %u -> %u, scene %u", g_state, state, scene);
        g_state = state;
    }
    if (g_frame % kReport) return;
    LOGI("speed: %u%% gate %u, %llu frames, %llu with a play scene, %llu slowed, %llu steps left out, %llu extra, state %u, scene %u",
         game::Opt().speed_percent, game::Opt().speed_gate, (unsigned long long)g_frame,
         (unsigned long long)g_play_frames, (unsigned long long)g_slow_frames, (unsigned long long)g_skipped,
         (unsigned long long)g_extra_steps, state, scene);
}

}  // namespace

// the pad poll, once a turn of the main loop: the frame's step is decided here. A step left out takes the poll with it
X86_EXTERN_FUNC(__imp__sub_00026F30);
X86_FUNC(sub_00026F30) {
    g_frame++;
    g_skip = false;
    g_extra = 0;
    const uint32_t percent = std::clamp(game::Opt().speed_percent, kMinPercent, kMaxPercent);
    if (percent != 100 && InPlay()) {
        g_slow_frames++;
        // percent hundredths of a step come in each frame; the whole steps are run, none when there isn't one
        g_owed += percent;
        const uint32_t steps = g_owed / 100;
        g_owed %= 100;
        if (steps == 0)
            g_skip = true;
        else
            g_extra = steps - 1;
    } else {
        g_owed = 0;
    }
    Report();
    if (g_skip) {
        g_skipped++;
        ctx.esp += 4;  // the poll's ret
        return;
    }
    __imp__sub_00026F30(ctx, base);
}

// the game state's handler, once a turn when the title isn't holding it
X86_EXTERN_FUNC(__imp__sub_00026420);
X86_FUNC(sub_00026420) {
    if (g_skip) {
        g_skip = false;
        ctx.esp += 4;  // its ret
        return;
    }
    const uint32_t extra = g_extra;
    g_extra = 0;
    __imp__sub_00026420(ctx, base);
    // a step beyond the frame's one is a poll and a step, as a frame of its own would run them. Each call is given a
    // return address to pop, as the main loop's. Not while the title holds its step, nor once play has been left
    for (uint32_t i = 0; i < extra && G<uint8_t>(kHeld) == 0 && PlayScene(); i++) {
        X86_PUSH32(0);
        __imp__sub_00026F30(ctx, base);
        X86_PUSH32(0);
        __imp__sub_00026420(ctx, base);
        g_extra_steps++;
    }
}

// the play scenes, which the camera director runs each frame of play
X86_EXTERN_FUNC(__imp__sub_00324900);
X86_FUNC(sub_00324900) {
    if (g_play != g_frame) g_play_frames++;
    g_play = g_frame;
    __imp__sub_00324900(ctx, base);
}

