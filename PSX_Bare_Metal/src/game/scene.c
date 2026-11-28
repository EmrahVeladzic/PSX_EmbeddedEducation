#include <scene.h>


#define OT_SLOTS    2048          
#define POOL_WORDS  16384    

static uint32_t ot[2][OT_SLOTS];        
static uint32_t pool[2][POOL_WORDS];    


TRANSFORM camera = {
    .translation = { 0, 768, 3000 },
    .rotation    = { 4096, 0, 0, 0 },
    .scale       = { 4096, 4096, 4096 }
};

static AFFINE c_affine;

static int16_t orbit_angle = 0;

uint32_t ambient_light = 0x00808080;


static DRAW_CTX draw_context;

ACTOR *scene_actors[MAX_ACTORS];

volatile bool release = true;

static volatile int frame = 0;

volatile bool second_framebuffer = false;


void vblank_irq(void){

    release = true;
    frame++;
    if(frame==TARGET_FPS){
        frame = 0;
    }
}

int get_frame(void){
    return frame;
}



void setup(void){

   SPU_Allocation *sfx = load_audio("ASSETS/RAVEN.WL",0);
    
    if(sfx){
        spu_play(0,sfx->origin,sfx->sample_rate);
    }

    load_texture("ASSETS/FONT.RPF");

    s_clear_color = 0x505050;

    TRANSFORM skeleton = {
        .translation = { -950, 0, -150 },
        .rotation    = { 0, 1060, 0, 3956 },      
        .scale       = { 4096, 4096, 4096 }
    };

    TRANSFORM raven = {
        .translation = { 850, 0, -750 },
        .rotation    = { 0, -1891, 0, 3633 },      
        .scale       = { 8192, 8192, 8192 }
    };

    TRANSFORM character = {
    .translation = { 0, -0, 450 },
    .rotation    = { 0, -2494, 0, 3250},         
    .scale       = { 4096, 4096, 4096 }
    };

    TRANSFORM minion = {
    .translation = { 950, 0, -150 },
    .rotation    = { 0, 3250, 0, 2494 },
    .scale       = { 4096, 4096, 4096 }
    };

    TRANSFORM flame = {
    .translation = { 0, 0, 0},
    .rotation    = { 0, 3250, 0, 2494 },
    .scale       = { 4096, 4096, 4096 }
    };

    create_actor (A_TYP_SKELETON, skeleton);

    create_actor(A_TYP_RAVEN,raven);

    create_actor(A_TYP_PLAYER,character);

    create_actor(A_TYP_MINION,minion);

    create_actor(A_TYP_FLAME,flame);

}

ACTOR *create_actor(uint32_t type, TRANSFORM initial_transform){

    for (size_t i = 0; i < MAX_ACTORS; i++)
    {

        if(!scene_actors[i]){

            ACTOR * actor = create_specific_actor(type);

            if(actor){

                actor->actor_transform=initial_transform;
                scene_actors[i] = actor;
                return actor;

            }

        }


    }
    

    return NULL;

}

void destroy_actor(ACTOR *actor){

    bool destroy_asset = true;
    bool destroy_texture = true;

    if(actor->animation_controller){
        free(actor->animation_controller);
    }

    for (size_t i = 0; i < MAX_ACTORS; i++)
    {
        if(scene_actors[i]==actor){
            scene_actors[i]=NULL;

        }
        else if(scene_actors[i]){

            if(scene_actors[i]->asset==actor->asset){
                destroy_asset=false;
            }

            if(scene_actors[i]->texture==actor->texture){
                destroy_texture=false;
            }


        }

    }

    if(destroy_asset){
        clear_asset(actor->asset);
    }
    if(destroy_texture){
        clear_texture(actor->texture);
    }
    
    free(actor);

}

static void set_active_affine(RIG *rig, AFFINE parent_affine, uint8_t index){

    if(rig && rig->joints && rig->joint_count>index){

        rig->joints[index].active_affine = multiply_affine(&parent_affine,&rig->joints[index].active_affine);

        if(rig->joints[index].child_count && rig->joints[index].child_indices){

            for (uint8_t i = 0; i < rig->joints[index].child_count; i++)
            {
                set_active_affine(rig,rig->joints[index].active_affine,rig->joints[index].child_indices[i]);
            }
            

        }


    }

}


static uint16_t channel_factor (uint8_t *frames, uint8_t count, uint8_t *cursor, uint8_t *next_out, uint8_t *r_frame){

    uint8_t current = *cursor;
    if(current>=(count-1)){
        current = 0;
        *cursor = 0;
        *r_frame=0;
    }
    uint8_t next = current+1;

    uint8_t rel_fr = *r_frame;

    *next_out = next;

    uint8_t beg = frames[current];

    uint8_t end = frames[next];


    if(end<beg){end+=TARGET_FPS;}

    if(rel_fr<beg){
        rel_fr+=TARGET_FPS;
    }

    if(rel_fr>=end){
        *cursor=next;
        return 4096;
    }


    rel_fr-=beg;
    end-=beg;


    return (uint16_t)(rel_fr*recip[end]);


}


void render_actor(ACTOR *actor, int delta_frame){

    int rng_switch = rand() & 0xFFF;

    if(!rng_switch){
        actor->anim_end=!actor->anim_start;
    }
 
    actor->relative_frame+=delta_frame;
    while(actor->relative_frame>=TARGET_FPS){
        actor->relative_frame-=TARGET_FPS;
    }


    if(actor->texture && actor->texture->frames>0){

        actor->tex_frame_counter += delta_frame;

        if(actor->tex_frame_counter>actor->texture->f_swap){
            actor->tex_frame_counter=0;
            actor->texture_frame++;

            if(actor->texture_frame==actor->texture->frames){
                actor->texture_frame=0;
            }
        }

    }


    AFFINE a = to_affine(&actor->actor_transform);
 
    AFFINE base = multiply_affine(&c_affine,&a);
 
    load_affine(&base);
 
    if (actor->texture)
    {
        draw_context.color_cmd = (0x24 << 24) | ambient_light;
        draw_context.tpage = actor->texture->texpage << 16;
        draw_context.clut = (actor->texture->clut_word + (actor->texture_frame << 6)) << 16;
    }
    else{
        draw_context.color_cmd = (0x20 << 24) | 0xFFFFFF;
    }
 
    RIG *rig = actor->asset->model->skeletal_rig;
 
    if(rig&&rig->joint_count>rig->root_index&&rig->joints){
 
        if(actor->anim_start<rig->anim_count&&actor->anim_end<rig->anim_count&&actor->animation_controller&&actor->animate){
 
            bool all_done = true;


            for (size_t i = 0; i < rig->joint_count; i++)
            {

                ANIM_CONTROLLER *ctrl = &actor->animation_controller[i];

                ctrl->relative_frame+=delta_frame;

                

                if(ctrl->relative_frame>=TARGET_FPS){
                    ctrl->relative_frame-=TARGET_FPS;
                }

                uint8_t target = ctrl->target_anim;
 
                const ANIM_TRACK *c_track = &rig->joints[i].tracks[target];
                const ANIM_TRACK *n_track = &rig->joints[i].tracks[actor->anim_end];

 
                TRANSFORM inter = rig->joints[i].init_trans;
                
                TRANSFORM goal = rig->joints[i].init_trans;
 

                uint8_t t_next = 0;
                uint8_t r_next = 0;
                uint8_t s_next = 0;
                uint16_t t_factor = 0;
                uint16_t r_factor = 0;
                uint16_t s_factor = 0;


                if(c_track->t_count && n_track->t_count){

                    if(ctrl->trs_flag & 0x4){
                        t_factor = 4096;
                        t_next = 1;
                    }
                    else{
                        t_factor = channel_factor(c_track->frames,c_track->t_count,&ctrl->t_current,&t_next,&ctrl->relative_frame);

                        if(t_factor>=4096 && target!=actor->anim_end){
                            ctrl->trs_flag |= 0x4;
                        }
                    }
                }

                if(c_track->r_count && n_track->r_count){

                    if(ctrl->trs_flag & 0x2){
                        r_factor = 4096;
                        r_next = 1;
                    }
                    else{
                        r_factor = channel_factor(c_track->frames+c_track->t_count,c_track->r_count,&ctrl->r_current,&r_next,&ctrl->relative_frame);

                        if(r_factor>=4096 && target!=actor->anim_end){
                            ctrl->trs_flag |= 0x2;
                        }
                    }
                }

                if(c_track->s_count && n_track->s_count){

                    if(ctrl->trs_flag & 0x1){
                        s_factor = 4096;
                        s_next = 1;
                    }
                    else{
                        s_factor = channel_factor(c_track->frames+c_track->t_count+c_track->r_count,c_track->s_count,&ctrl->s_current,&s_next,&ctrl->relative_frame);

                        if(s_factor>=4096 && target!=actor->anim_end){
                            ctrl->trs_flag |= 0x1;
                        }
                    }
                }
       
                if(ctrl->trs_flag==0x7){
                    ctrl->target_anim=actor->anim_end;
                    ctrl->trs_flag=0;
                    ctrl->t_current=0;
                    ctrl->r_current=0;
                    ctrl->s_current=0;
                    ctrl->relative_frame=0;
                    c_track=n_track;
                    t_next=1;
                    r_next=1;
                    s_next=1;
                    t_factor=0;
                    r_factor=0;
                    s_factor=0;
                }

                target = ctrl->target_anim;

                if(target!=actor->anim_end){
                    all_done=false;

                    goal.translation = n_track->translations[0];
                    goal.rotation = n_track->rotations[0];
                    goal.scale = n_track->scales[0];
                }                   
                else{
                    goal.translation = n_track->translations[t_next];
                    goal.rotation = n_track->rotations[r_next];
                    goal.scale = n_track->scales[s_next];
                } 

                
                inter.translation = interpolate_vec3(&c_track->translations[t_next-1],&goal.translation,t_factor);
                inter.rotation = interpolate_quat(&c_track->rotations[r_next-1],&goal.rotation,r_factor);
                inter.scale = interpolate_svec3(&c_track->scales[s_next-1],&goal.scale,s_factor);
            
 
                rig->joints[i].active_affine = to_affine(&inter);
 
            }

            if(all_done){
                actor->anim_start=actor->anim_end;
            }


            
        }
        else{
 
            for (size_t i = 0; i < rig->joint_count; i++)
            {
                rig->joints[i].active_affine = to_affine(&rig->joints[i].init_trans);
            }
 
        }
 
        set_active_affine(rig,base,rig->root_index);
    }
 
 
    for (size_t i = 0; i < actor->asset->model->mesh_count; i++)
    {
 
        if(rig&&actor->asset->model->meshes[i].bone_index<rig->joint_count){
 
            load_affine(&rig->joints[actor->asset->model->meshes[i].bone_index].active_affine);
        }
        else{
            load_affine(&base);
        }
 
 
        draw_context.packet = queue_mesh(&actor->asset->model->meshes[i],&draw_context);
 
    }
 
 
}

void submit_scene(void){
    execute_scene_draw(ot[second_framebuffer], OT_SLOTS, second_framebuffer ? F_BUFF_X0 : F_BUFF_X1, second_framebuffer ? F_BUFF_Y0 : F_BUFF_Y1);
}


void tick(int delta_frame){

    orbit_angle = (int16_t)((orbit_angle + 8) & 4095);   
    int16_t half = (int16_t)(orbit_angle >> 1);
    camera.rotation = (QUAT){ fx_cos(half), 0, (int16_t)(-fx_sin(half)), 0 };


    for (size_t i = 0; i < MAX_ACTORS; i++)
    {

        if(scene_actors[i] && scene_actors[i]->tick){

            scene_actors[i]->tick(scene_actors[i],delta_frame);

        }


    }

    c_affine = to_affine(&camera);

    if(IS_INTERLACED){
        c_affine.rotation_scale.r21 *= 2;
        c_affine.rotation_scale.r22 *= 2;
        c_affine.rotation_scale.r23 *= 2;
        c_affine.translation.y      *= 2;
    }


    start_dma_transfer(DMA_CH_OTC, &ot[second_framebuffer? 1 : 0][OT_SLOTS - 1], OT_SLOTS, DMA_STEP_BACKWARD | DMA_START | DMA_FORCE, true);

    draw_context.ot = ot[second_framebuffer? 1: 0];
    draw_context.packet = pool[second_framebuffer? 1: 0];
    draw_context.packet_end = pool[second_framebuffer? 1: 0] + POOL_WORDS;
    
    for (size_t i = 0; i < MAX_ACTORS; i++)
    {

        if(scene_actors[i] && scene_actors[i]->asset && scene_actors[i]->asset->model && scene_actors[i]->asset->model->mesh_count && scene_actors[i]->asset->model->meshes){

            render_actor(scene_actors[i],delta_frame);

        }


    }

}

