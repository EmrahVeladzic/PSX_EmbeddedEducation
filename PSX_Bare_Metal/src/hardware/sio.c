#include <sio.h>
#include <interrupts.h>

volatile uint8_t input_w_index = 0;

volatile CONTROLLER_STATE input[4] = {
    {.id = CONTROLLER_NONE},
    {.id = CONTROLLER_NONE},
    {.id = CONTROLLER_NONE},
    {.id = CONTROLLER_NONE},
};

volatile CONTROLLER_ID cached_id = CONTROLLER_NONE;

volatile uint8_t payload_byte_counter = 0;

void sio0_irq(void){

    uint8_t temp = _MMIO8(SIO_DATA_REGISTER(0));
    bool second_pad = (input_w_index & 0x1)? true: false;

    uint8_t temp_analog = temp;

    if(temp_analog>DEADZONE_MIN && temp_analog<DEADZONE_MAX){
        temp_analog=0x80;
    }

    if(payload_byte_counter){

        if((cached_id>>8) == 0xFF){

            if(temp != 0x5A){
                cached_id = CONTROLLER_NONE;
                payload_byte_counter = 0;
                return;
            }

            cached_id = (0x5A00 | (cached_id&0xFF));
        }
        else{

            if(cached_id == CONTROLLER_DIGITAL){

               
                input[input_w_index].buttons.raw = (uint8_t)~temp;     
                
             
            }
            else{

                switch (payload_byte_counter)
                {
                case 6:
                    input[input_w_index].buttons.raw = (uint8_t)~temp;
                    break;
                
                case 5:
                    input[input_w_index].buttons.raw |= ((uint8_t)~temp) << 8;
                    break;
                
                case 4:
                    input[input_w_index].rx = temp_analog;
                    break;
                
                case 3:
                    input[input_w_index].ry = temp_analog;
                    break;

                default :
                    input[input_w_index].lx = temp_analog;
                    break;

                }

            }


        }


        payload_byte_counter--;

       
        if(payload_byte_counter){

            uint16_t req = SIO_TX_ENABLE | SIO_DTR | SIO_RX_ENABLE | SIO_ACK | SIO_DSRIEN;

            if(second_pad){
                req |= SIO0_AB_PORT;
            }

            _MMIO16(SIO_CONTROL_REGISTER(0))=req;
            _MMIO8(SIO_DATA_REGISTER(0)) = 0x00;

        }
    }
    else{

        switch (temp)
        {
        case 0xFF:
            if(cached_id!=CONTROLLER_NONE){
                payload_byte_counter = 0;
                return;
            }

            break;;

        case 0x41:
            payload_byte_counter = 3;
            cached_id = 0xFF00 | temp;
            break;

        case 0x53:
        case 0x73:
            payload_byte_counter = 7;
            cached_id = 0xFF00 | temp;
            break;
        
        default:
            payload_byte_counter=0;
            cached_id = CONTROLLER_NONE;            
            return;
        }


        uint16_t req = SIO_TX_ENABLE | SIO_DTR | SIO_RX_ENABLE | SIO_ACK | SIO_DSRIEN;

        if(second_pad){
            req |= SIO0_AB_PORT;
        }

        _MMIO16(SIO_CONTROL_REGISTER(0))=req;
        _MMIO8(SIO_DATA_REGISTER(0)) = (temp == 0xFF) ? SIO_CMD_PAD_READ : 0x00;



    }



    
}

void sio_init(void){

    _MMIO16(SIO_CONTROL_REGISTER((0))) = SIO_RESET;
    _MMIO16(SIO_CONTROL_REGISTER((1))) = SIO_RESET;

    _MMIO16(SIO_MODE_REGISTER((1))) = SIO1_BAUD_STOP;
    _MMIO16(SIO_MODE_REGISTER((0))) = SIO_BAUD_MUL_1|SIO_CHLEN_8;

    _MMIO16(SIO_BAUD_RATE_REGISTER(0))=BAUD_250KHZ;

    _MMIO16(SIO_CONTROL_REGISTER((0))) = 0x0;
    _MMIO16(SIO_CONTROL_REGISTER((1))) = 0x0;

    set_interrupt_channel(I_MASK_CTRL_MEM,true);


}