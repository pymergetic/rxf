/*
 * # The boot chain
 *
 * The bootstrap order on a machine with nothing:
 *
 * ```
 * loader bytes → unpack → setup → init → the band lives
 * ```
 *
 * This chapter walks a user through the chain door by door —
 * the {doc}`bootstrap` cluster — and the bind `init` hands
 * off to.
 *
 * ## unpack: the first read
 *
 * An image ships as `[seat binary][band]` — loader bytes in
 * front. `pymergetic.rxf.intrinsic.bootstrap.unpack` scans the
 * 8-aligned candidates for the band (the root shape, the magic
 * stamp at its derived place) and answers where the band starts
 * and what its world words say. Loader bytes that look like a
 * root by chance are refused by the magic check.
 *
 * ## setup: make the band usable
 *
 * `bootstrap.setup` is the self-build step: write the world
 * words (offset — where the loader put it; size — the
 * frontier), rebuild the index pairs from a walk and freeze.
 * The self-build half, `bootstrap.setup_arch`, compiles the
 * floor's sources — every Impl carrying `code.source.text`
 * names its Source object — through the floor's own compiler.
 *
 * ## init: the hand-off
 *
 * `pymergetic.rxf.intrinsic.core.init` is the last bootstrap
 * step: resolve the arch, bind `pymergetic.rxf.intrinsic.init`
 * live (the Face's current names the Impl, the Impl's binary
 * pair names the Binary), pin it once — the first binary stays
 * alive for the life of the band. The host seats answer the
 * bind; the machine jump is the firmware seat's.
 *
 * ```python
 * from pymergetic.rxf.intrinsic.core import init
 *
 * bind = init(band, arch_id)  # {'impl_id', 'binary_id', 'arch_id', 'entry', 'pin'}
 * ```
 *
 * ## pack: the image out
 *
 * `bootstrap.pack` lays a band into an image with loader bytes
 * in front; `bootstrap.pack_seated` cross-emits the seat stub
 * for the TARGET arch through the floor's own compiler and
 * ships `[seat of the target][band]` — a builder on x86_64
 * writes an aarch64 image and the aarch64 board boots it.
 *
 * ## The full law
 *
 * Every door of the chain — with the full signatures and
 * refusal semantics — lives in {doc}`bootstrap` and
 * {doc}`core` (the init bind). The compiler the self-build
 * runs is {doc}`compiler`.
 */
