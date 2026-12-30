// Fork (scubasteve2365): tests for fork_gi_roles.hpp, the fixed roles of the "one indirect light for both eyes" pass.
#include "fork_gi_roles.hpp"

#include <cstdio>

using namespace evr::fork::giRoles;

static int checks = 0, failures = 0;
static void expect(bool ok, const char* what) {
    ++checks;
    if (!ok) { ++failures; std::printf("FAIL %s\n", what); }
}
static uint64_t f = 100;
static void begin(uint32_t eyes) { frame = ++f; mask = eyes; }
// One lighting dispatch; a give or a take is carried out as the layer does.
static Role pass(uint32_t w, uint32_t h) {
    const auto d = decide(w, h);
    if (d.role == Role::Give) gave(w, h, d.frame);
    if (d.role == Role::Take) took();
    return d.role;
}

int main() {
    const uint32_t W = 1400, H = 1217, OW = 587, OH = 330;
    mode = 2;

    // Nothing known yet: every dispatch counts as an eye.
    begin(3);
    expect(pass(W, H) == Role::Give, "both eyes, first frame: left gives");
    expect(pass(W, H) == Role::Take, "both eyes, first frame: right takes");

    // The game's own view is learned as the smaller of two sizes in a frame; the rest of that frame stays legacy.
    begin(3);
    expect(pass(OW, OH) == Role::Give, "own view not known yet: taken for an eye once");
    expect(pass(W, H) == Role::Legacy, "the second size teaches the own view, legacy");
    expect(pass(W, H) == Role::Legacy, "the rest of the learning frame is legacy too");

    // Both eyes, size known: left gives, right takes.
    begin(3);
    expect(pass(W, H) == Role::Give, "both eyes: left gives");
    expect(pass(W, H) == Role::Take, "both eyes: right takes");

    // The game's own view takes no part, wherever it comes in the frame.
    begin(3);
    expect(pass(OW, OH) == Role::Skip, "own view skipped");
    expect(pass(W, H) == Role::Give, "left gives after the own view");
    expect(pass(W, H) == Role::Take, "right takes after the own view");

    // One eye a frame: left gives, right takes the kept light of the frame before.
    begin(1);
    expect(pass(W, H) == Role::Give, "left alone gives");
    begin(2);
    expect(pass(W, H) == Role::Take, "right alone takes");
    begin(2);
    expect(pass(OW, OH) == Role::Skip, "own view on a right eye frame");
    expect(pass(W, H) == Role::Take, "right takes again (2 frames old)");
    begin(2);
    expect(pass(W, H) == Role::Take, "3 frames old still taken");
    begin(2);
    expect(pass(W, H) == Role::Skip, "4 frames old: the right eye keeps its own");

    // The right eye never gives, the left eye never takes.
    begin(1);
    expect(pass(W, H) == Role::Give, "left gives");
    begin(1);
    expect(pass(W, H) == Role::Give, "left gives twice in a row");
    begin(2);
    expect(pass(W, H) == Role::Take, "right takes");
    expect(pass(W, H) == Role::Skip, "a second eye pass in a one eye frame is skipped");

    // Another eye size (the game's automatic resolution scale): still eyes, and the kept light must have the taker's size.
    begin(1);
    expect(pass(1000, 900) == Role::Give, "new size: left gives");
    begin(2);
    expect(pass(1000, 900) == Role::Take, "new size: right takes");
    begin(2);
    expect(pass(1100, 950) == Role::Skip, "the kept light has another size: the right eye keeps its own");
    begin(3);
    expect(pass(OW, OH) == Role::Skip, "own view still known");
    expect(pass(1000, 900) == Role::Give, "left gives");
    expect(pass(1000, 900) == Role::Take, "right takes");

    // Off and momotori's own pairing.
    mode = 1;
    begin(3);
    expect(pass(1000, 900) == Role::Skip, "mode 1: off");
    mode = 0;
    begin(3);
    expect(pass(1000, 900) == Role::Legacy, "mode 0: legacy");
    mode = 2;
    begin(2);
    expect(pass(1000, 900) == Role::Skip, "after legacy frames nothing is kept: the right eye keeps its own");

    std::printf(failures ? "FAILED %d of %d checks\n" : "PASS %d checks\n", failures ? failures : checks, checks);
    return failures ? 1 : 0;
}
