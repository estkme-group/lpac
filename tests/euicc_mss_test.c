#include <criterion/criterion.h>

#include "euicc/euicc.h"

/* The ES10x MSS default (estkme-group/lpac#474): the initial SBPP segment
 * (~183 B on production profiles) must fit a single STORE DATA — the old
 * default 120 split it and the card's rejection surfaced only as
 * unmapped "unknown,unknown". The default is 250: transportable across
 * every driver (255 overflows the PC/SC u8 total length, #473) while
 * covering the observed segment sizes. */

static int stub_connect(struct euicc_ctx *ctx) {
    (void)ctx;
    return 0;
}
static void stub_disconnect(struct euicc_ctx *ctx) { (void)ctx; }
static int stub_logic_channel_open(struct euicc_ctx *ctx, const uint8_t *aid, uint8_t aid_len) {
    (void)ctx;
    (void)aid;
    (void)aid_len;
    return 1; /* no channel — enough to reach init */
}
static void stub_logic_channel_close(struct euicc_ctx *ctx, uint8_t channel) {
    (void)ctx;
    (void)channel;
}
static int stub_transmit(struct euicc_ctx *ctx, uint8_t **rx, uint32_t *rx_len, const uint8_t *tx, uint32_t tx_len) {
    (void)ctx;
    (void)tx;
    (void)tx_len;
    *rx = NULL;
    *rx_len = 0;
    return -1;
}

static const struct euicc_apdu_interface stub_apdu = {
    .connect = stub_connect,
    .disconnect = stub_disconnect,
    .logic_channel_open = stub_logic_channel_open,
    .logic_channel_close = stub_logic_channel_close,
    .transmit = stub_transmit,
};

Test(euicc_mss, default_covers_the_initial_sbpp_segment) {
    struct euicc_ctx ctx = {0};
    ctx.apdu.interface = &stub_apdu;
    cr_assert_eq(euicc_init(&ctx), 0, "init with a stub driver must succeed");
    cr_assert_eq(ctx.es10x_mss, 250,
                 "the default must be 250: >= the observed ~183 B initial SBPP segment "
                 "and <= every driver's transport limit (255 truncates on PC/SC, #473)");
    euicc_fini(&ctx);
}

Test(euicc_mss, default_replaces_the_splitting_120) {
    struct euicc_ctx ctx = {0};
    ctx.apdu.interface = &stub_apdu;
    euicc_init(&ctx);
    cr_assert_gt(ctx.es10x_mss, 183, "any default <= 183 splits the observed initial segment (the #474 failure)");
    euicc_fini(&ctx);
}
