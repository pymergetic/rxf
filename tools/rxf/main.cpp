/* rxf — the band tool: the floor's doors as one driver.
 *
 * The groups (one cluster of the architecture each — the same
 * split the seats prove):
 *
 *   rxf cc    emit <door.c> [--arch A] [-o out.bin]   the C compiler: snippet-C to PIC bytes
 *   rxf cc    call <door.c> [args ...]                emit + mmap + call (the host proof)
 *   rxf band  genesis [-o out.band]                   the genesis band (uint tree + the 16 op doors)
 *   rxf band  info <band> [--find path]               open + world words + census
 *   rxf rx    compile <mod.rx> [-b base] [-o out]     .rx text onto the band (flow.lower)
 *   rxf rx    print <band> <module>                   the objects back to canonical .rx
 *   rxf rx    run <band> <module> <def> [k=v ...]     bind + run_of -> the answer
 *   rxf image pack <band> [--arch A] [-o img]         [seat][band] (pack_seated, cross-emit)
 *   rxf image unpack <img>                           the scan: where the band sits
 *
 * THE HONEST CUTS (documented, never hidden):
 *   - cc call runs slot-free units only (nslots must be 0: the
 *     host has no alias table — the bridge of the tests).
 *   - rx run binds params BY NAME (k=v): the proven bind_params
 *     idiom; positional binding needs param marks the lowering
 *     does not lay yet.
 *   - image pack needs the seat text (--seat, default the
 *     package path); pack never reads the filesystem itself.
 *   - rx compile lowers through the C door; the composed path
 *     rides the last selfhost rung, then only this call moves.
 */

#include <cstdio>
#include <string>

int cmd_cc(int argc, char **argv);
int cmd_band(int argc, char **argv);
int cmd_rx(int argc, char **argv);
int cmd_image(int argc, char **argv);

static int usage() {
    std::fprintf(stderr, "usage: rxf <cc|band|rx|image> <verb> ...\n");
    return 2;
}

int main(int argc, char **argv) {
    if (argc < 3) {
        return usage();
    }
    const std::string group(argv[1]);
    if (group == "cc") {
        return cmd_cc(argc - 2, argv + 2);
    }
    if (group == "band") {
        return cmd_band(argc - 2, argv + 2);
    }
    if (group == "rx") {
        return cmd_rx(argc - 2, argv + 2);
    }
    if (group == "image") {
        return cmd_image(argc - 2, argv + 2);
    }
    return usage();
}

/* ---- shared file io + the refuse words: cli_util.hpp ---- */
