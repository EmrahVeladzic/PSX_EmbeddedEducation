#ifndef SIO_H
#define SIO_H

#include <mmio.h>

#define DEADZONE_MIN 0x70
#define DEADZONE_MAX 0x90

#define BAUD_250KHZ 0x0088

typedef enum sio0_address : uint8_t{
    SIO_ADDR_CONTROLLER = 0x01,
    SIO_ADDR_MEMCARD = 0x81,
}SIO0_ADDRESS;

typedef enum sio0_command : uint8_t{
    SIO_CMD_PAD_READ = 0x42,
    SIO_CMD_PAD_CONFIG = 0x43,
    SIO_CMD_CARD_READ = 0x52,
    SIO_CMD_CARD_WRITE = 0x57,
}SIO0_COMMAND;

typedef enum sio_ctrl_m : uint16_t{

    SIO_TX_ENABLE = 0x01,
    SIO_DTR = 0x02,
    SIO_RX_ENABLE = 0x04,
    SIO1_BRK = 0x08,
    SIO_ACK = 0x10,
    SIO1_RTS = 0x20,
    SIO_RESET = 0x40,
    SIO_TXIEN = 0x400,
    SIO_RXIEN = 0x800,
    SIO_DSRIEN = 0x1000,
    SIO0_AB_PORT = 0x2000,

}SIO_CONTROL_MASK;

typedef enum sio_mode_m : uint16_t{

    SIO1_BAUD_STOP = 0x0,
    SIO_BAUD_MUL_1 = 0x1,
    SIO_BAUD_MUL_16 = 0x2,
    SIO_BAUD_MUL_64 = 0x3,
    SIO_CHLEN_5 = 0x0,
    SIO_CHLEN_6 = 0x4,
    SIO_CHLEN_7 = 0x8,
    SIO_CHLEN_8 = 0xC,
    SIO_P_ENABLE = 0x10,
    SIO_P_EVEN = 0x20,
    SIO0_CLK_P = 0x100,

}SIO_MODE_MASK ;


#define SIO_DATA_REGISTER(n) (0x1F801040 + (0x10*(n)))
#define SIO_STATUS_REGISTER(n) (0x1F801044 + (0x10*(n)))
#define SIO_MODE_REGISTER(n) (0x1F801048 + (0x10*(n)))
#define SIO_CONTROL_REGISTER(n) (0x1F80104A + (0x10*(n)))
#define SIO_BAUD_RATE_REGISTER(n) (0x1F80104E + (0x10*(n)))

#define SIO0_SELECT_FIRST do{_MMIO16(SIO_CONTROL_REGISTER((0)))&=(~SIO0_AB_PORT);}while(false)
#define SIO0_SELECT_SECOND do{_MMIO16(SIO_CONTROL_REGISTER((0)))|=SIO0_AB_PORT;}while(false)

#define SIO0_SELECT_CONTROLLER do{_MMIO8(SIO_DATA_REGISTER(0))=SIO_ADDR_CONTROLLER;}while(false)
#define SIO0_SELECT_MEMCARD do{_MMIO8(SIO_DATA_REGISTER(0))=SIO_ADDR_MEMCARD;}while(false)


typedef enum controller_id : uint16_t{

    CONTROLLER_DIGITAL = 0x5A41,
    CONTROLLER_ANALOG_PAD = 0x5A73,
    CONTROLLER_ANALOG_STICK = 0x5A53,
    CONTROLLER_NONE = 0xFFFF,

}CONTROLLER_ID;

typedef union controller_buttons {
    uint16_t raw;
    struct {
        uint16_t select   : 1;
        uint16_t l3       : 1;
        uint16_t r3       : 1;
        uint16_t start    : 1;
        uint16_t up       : 1;
        uint16_t right    : 1;
        uint16_t down     : 1;
        uint16_t left     : 1;
        uint16_t l2       : 1;
        uint16_t r2       : 1;
        uint16_t l1       : 1;
        uint16_t r1       : 1;
        uint16_t triangle : 1;
        uint16_t circle   : 1;
        uint16_t cross    : 1;
        uint16_t square   : 1;
    };
}CONTROLLER_BUTTONS;

typedef struct controller_state {
    CONTROLLER_BUTTONS buttons;
    CONTROLLER_ID id;
    uint8_t rx;
    uint8_t ry;
    uint8_t lx;
    uint8_t ly;

}CONTROLLER_STATE;

extern volatile CONTROLLER_ID cached_id;


extern volatile uint8_t input_w_index;

extern volatile uint8_t payload_byte_counter;


extern volatile CONTROLLER_STATE input[4];


void sio0_irq(void);

void sio_init(void);

#endif

