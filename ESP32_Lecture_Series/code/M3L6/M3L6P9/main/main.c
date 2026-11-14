// Hands-on 1 (TRM 19.3.3): one FIFO register address, two separate FIFOs.
// Write to the address = Tx_FIFO, read from the address = Rx_FIFO.
// Internal loopback (UART_LOOPBACK): no wires needed.
#include <stdio.h>
#include <stdint.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define REG(a)   (*(volatile uint32_t *)(a))
#define UART2    0x3FF6E000u            // base address, TRM 19.4.1
#define FIFO     REG(UART2 + 0x00)      // UART_FIFO_REG
#define CLKDIV   REG(UART2 + 0x14)      // UART_CLKDIV_REG
#define STATUS   REG(UART2 + 0x1C)      // UART_STATUS_REG
#define CONF0    REG(UART2 + 0x20)      // UART_CONF0_REG
#define RXCNT()  ((unsigned)(STATUS & 0xFF))          // STATUS[7:0]   = RXFIFO_CNT
#define TXCNT()  ((unsigned)((STATUS >> 16) & 0xFF))  // STATUS[23:16] = TXFIFO_CNT

// UART2 is clock-gated until enabled (DPORT registers)
#define DPORT_PERIP_CLK_EN_REG  REG(0x3FF000C0u)
#define DPORT_PERIP_RST_EN_REG  REG(0x3FF000C4u)
#define UART2_BIT               (1u << 23)

void app_main(void)
{
    DPORT_PERIP_CLK_EN_REG |=  UART2_BIT;   // clock UART2
    DPORT_PERIP_RST_EN_REG |=  UART2_BIT;   // pulse reset
    DPORT_PERIP_RST_EN_REG &= ~UART2_BIT;

    CLKDIV = 694 | (7 << 20);           // 115200 baud (explained in Part 3)
    CONF0 |= (1 << 14);                 // UART_LOOPBACK: Tx feeds Rx internally
    while (RXCNT()) (void)FIFO;         // empty the Rx_FIFO first

    printf("Tx_FIFO bytes before : %u\n", TXCNT());
    printf("Rx_FIFO bytes before : %u\n", RXCNT());

    FIFO = 'A';                         // write -> goes into Tx_FIFO

    unsigned tx_now = TXCNT();          // snapshot right after the write
    unsigned rx_now = RXCNT();          // Rx_FIFO is still empty: byte is on its way
    printf("Tx_FIFO right after write : %u\n", tx_now);
    printf("Rx_FIFO right after write : %u\n", rx_now);

    while (RXCNT() == 0) ;              // Tx_FSM sends it, loopback puts it in Rx_FIFO
    printf("Rx_FIFO after arrival     : %u\n", RXCNT());
    printf("read from FIFO            : %c\n", (char)FIFO);   // read -> comes out of Rx_FIFO
    printf("Rx_FIFO bytes left        : %u\n", RXCNT());
}
