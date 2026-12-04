#include <criterion/criterion.h>
#include <criterion/parameterized.h>

#include <PCSC/wintypes.h>
#include <PCSC/winscard.h>

#include <stdlib.h>
#include <string.h>

#include "driver.h"
#include "euicc/euicc.h"

/* A STORE DATA APDU is a 5-byte header followed by its data. At the ES10x maximum of 255
 * data bytes the buffer handed to SCardTransmit is 260 bytes, more than a uint8_t can
 * hold. The SCard* calls below replace the PC/SC service, so no reader is needed. */

extern DRIVER_INTERFACE;

struct fake_service {
    uint8_t tx[260];
    DWORD tx_len;
};

static struct fake_service service;

LONG __wrap_SCardEstablishContext(DWORD dwScope, LPCVOID pvReserved1, LPCVOID pvReserved2, LPSCARDCONTEXT phContext) {
    (void)dwScope;
    (void)pvReserved1;
    (void)pvReserved2;
    *phContext = 1;
    return SCARD_S_SUCCESS;
}

LONG __wrap_SCardListReaders(SCARDCONTEXT hContext, LPCSTR mszGroups, LPSTR mszReaders, LPDWORD pcchReaders) {
    (void)hContext;
    (void)mszGroups;
    (void)mszReaders;
    (void)pcchReaders;
    return SCARD_S_SUCCESS;
}

LONG __wrap_SCardTransmit(SCARDHANDLE hCard, const SCARD_IO_REQUEST *pioSendPci, LPCBYTE pbSendBuffer,
                          DWORD cbSendLength, SCARD_IO_REQUEST *pioRecvPci, LPBYTE pbRecvBuffer,
                          LPDWORD pcbRecvLength) {
    (void)hCard;
    (void)pioSendPci;
    (void)pioRecvPci;

    service.tx_len = cbSendLength;
    if (cbSendLength <= sizeof(service.tx)) {
        memcpy(service.tx, pbSendBuffer, cbSendLength);
    }

    /* SW 9000 with no body */
    pbRecvBuffer[0] = 0x90;
    pbRecvBuffer[1] = 0x00;
    *pcbRecvLength = 2;
    return SCARD_S_SUCCESS;
}

struct transmit_case {
    uint32_t data_len;
    DWORD total_len;
};

ParameterizedTestParameters(pcsc_transmit, full_apdu_length_reaches_scardtransmit) {
    /* 250 data bytes: the largest APDU a uint8_t still holds (unchanged behaviour);
     * 251 and 255: the two totals that do not. */
    static struct transmit_case cases[] = {{250, 255}, {251, 256}, {255, 260}};
    return cr_make_param_array(struct transmit_case, cases, sizeof(cases) / sizeof(cases[0]), NULL);
}

ParameterizedTest(struct transmit_case *tc, pcsc_transmit, full_apdu_length_reaches_scardtransmit) {
    struct euicc_apdu_interface apdu;
    struct euicc_ctx ctx = {0};
    uint8_t tx[260] = {0x80, 0xE2, 0x91, 0x00};
    uint8_t *rx = NULL;
    uint32_t rx_len = 0;

    tx[4] = (uint8_t)tc->data_len;
    memset(tx + 5, 0xA5, tc->data_len);
    memset(&service, 0, sizeof(service));

    cr_assert_eq(driver_if.init(&apdu), 0);
    ctx.apdu.interface = &apdu;

    cr_assert_eq(apdu.transmit(&ctx, &rx, &rx_len, tx, 5 + tc->data_len), 0);
    cr_assert_eq(service.tx_len, tc->total_len,
                 "SCardTransmit must get the whole APDU: %u data bytes are %u bytes with the header (got cbSendLength "
                 "= %u)",
                 (unsigned)tc->data_len, (unsigned)tc->total_len, (unsigned)service.tx_len);
    cr_expect_arr_eq(service.tx, tx, tc->total_len, "the buffer SCardTransmit gets must be the APDU, unmodified");

    free(rx);
    driver_if.fini(&apdu);
}
