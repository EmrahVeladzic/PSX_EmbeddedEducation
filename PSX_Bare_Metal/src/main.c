#include <scene.h>
#include <hardware.h>

int main(void){

    GP1_DISPLAY_ENABLE(false);

    set_screen_offset(FIX_SHL(SCREEN_W/2,16),FIX_SHL(SCREEN_H/2,16),PROJ_DIST,Z_SCALE_FACTOR);

    SPU_KEY_OFF(0);
   
    setup();

    int last_frame = get_frame();

    sio_init();

    set_interrupt_channel(I_MASK_VBLANK,true);

    for (int f = last_frame;; f = get_frame()){
        
        int delta = f - last_frame;
        if(delta<0){delta+=TARGET_FPS;}

        set_interrupt_channel(I_MASK_CTRL_MEM,false);
        _MMIO16(SIO_CONTROL_REGISTER(0)) = 0;
        clear_irq(I_MASK_CTRL_MEM);

        if(payload_byte_counter==1 && (cached_id>>8)==0x5A){

            uint8_t temp_input = _MMIO8(SIO_DATA_REGISTER(0));

            if(cached_id==CONTROLLER_DIGITAL){
                input[input_w_index].buttons.raw |= ((uint8_t)~temp_input)<<8;
            }
            else{
                if(temp_input>DEADZONE_MIN && temp_input<DEADZONE_MAX){temp_input=0x80;}
                input[input_w_index].ly = temp_input;
            }


            input[input_w_index].id = cached_id;
        }

        while(_MMIO32(SIO_STATUS_REGISTER(0)) & 0x2){
            (void)_MMIO8(SIO_DATA_REGISTER(0));
        }

        payload_byte_counter = 0;
        cached_id = CONTROLLER_NONE;

        input[((input_w_index+2)&0x3)].id=CONTROLLER_NONE;
        input_w_index = (input_w_index+1)&0x3;


        input[input_w_index].id = CONTROLLER_NONE;
        input[input_w_index].buttons.raw = 0;
        input[input_w_index].rx = 0x80;
        input[input_w_index].ry = 0x80;
        input[input_w_index].lx = 0x80;
        input[input_w_index].ly = 0x80;

        set_interrupt_channel(I_MASK_CTRL_MEM,true);

        uint16_t req = SIO_TX_ENABLE | SIO_DTR | SIO_RX_ENABLE | SIO_ACK | SIO_DSRIEN;

        if(input_w_index & 0x1){
            req |= SIO0_AB_PORT;
        }

        _MMIO16(SIO_CONTROL_REGISTER(0)) = req;
        _MMIO8(SIO_DATA_REGISTER(0)) = SIO_ADDR_CONTROLLER;

        tick(delta);
        last_frame = f;

        DMA_SYNC(DMA_CH_GPU);
        GPU_WAIT_CMD_READY();

        release = false;

        while (!release)
        {
            __asm__ volatile ("");
        }

        if(!IS_INTERLACED){
        
            uint16_t draw_x = second_framebuffer ? F_BUFF_X0 : F_BUFF_X1;
            uint16_t draw_y = second_framebuffer ? F_BUFF_Y0 : F_BUFF_Y1;
            uint16_t show_x = second_framebuffer ? F_BUFF_X1 : F_BUFF_X0;
            uint16_t show_y = second_framebuffer ? F_BUFF_Y1 : F_BUFF_Y0;

            GP1_DISPLAY_START(show_x, show_y);

            GP0_DRAW_AREA_TL(draw_x, draw_y);
            GP0_DRAW_AREA_BR(draw_x + SCREEN_W - 1, draw_y + SCREEN_H - 1);
            GP0_DRAW_OFFSET(draw_x, draw_y);

        }

        submit_scene();

        second_framebuffer=!second_framebuffer;


    }
    

    return 0;
}