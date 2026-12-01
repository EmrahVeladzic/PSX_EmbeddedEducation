#include <scene.h>


#define OT_SLOTS    2048
#define POOL_WORDS  16384

static uint32_t ot[2][OT_SLOTS];
static uint32_t pool[2][POOL_WORDS];

#define TRANSITION_TIME (TARGET_FPS>>2)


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

    if(end<=beg){end+=TARGET_FPS;}

    end-=beg;

    if(rel_fr<beg){
        rel_fr+=TARGET_FPS;
    }

    rel_fr-=beg;

    if(rel_fr>=end){
        *cursor=next;
        return 4096;
    }

    return (uint16_t)(rel_fr*recip[end]);

}


void render_actor(ACTOR *actor, int delta_frame){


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
                const ANIM_TRACK *track = &rig->joints[i].tracks[ctrl->target_anim];

                TRANSFORM inter;

                if(ctrl->blending){

                    all_done = false;

                    TRANSFORM goal = {
                        .translation = track->translations[0],
                        .rotation    = track->rotations[0],
                        .scale       = track->scales[0]
                    };

                    ctrl->relative_frame += delta_frame;

                    uint16_t f = 4096;

                    if(ctrl->relative_frame<TRANSITION_TIME){
                        f = (uint16_t)(ctrl->relative_frame*recip[TRANSITION_TIME]);
                    }
                    else{
                        ctrl->blending = false;
                        ctrl->relative_frame=0;
                    }

                    inter.translation = interpolate_vec3(&ctrl->blend_from.translation,&goal.translation,f);
                    inter.rotation = interpolate_quat(&ctrl->blend_from.rotation,&goal.rotation,f);
                    inter.scale = interpolate_svec3(&ctrl->blend_from.scale,&goal.scale,f);
                }
                else{

                    ctrl->relative_frame += delta_frame;

                    if(ctrl->relative_frame>=TARGET_FPS){
                        ctrl->relative_frame-=TARGET_FPS;
                    }

                    uint8_t next;
                    uint16_t f;

                    f = channel_factor(track->frames,track->t_count,&ctrl->t_current,&next,&ctrl->relative_frame);
                    inter.translation = interpolate_vec3(&track->translations[ctrl->t_current],&track->translations[next],f);

                    f = channel_factor(track->frames+track->t_count,track->r_count,&ctrl->r_current,&next,&ctrl->relative_frame);
                    inter.rotation = interpolate_quat(&track->rotations[ctrl->r_current],&track->rotations[next],f);

                    f = channel_factor(track->frames+track->t_count+track->r_count,track->s_count,&ctrl->s_current,&next,&ctrl->relative_frame);
                    inter.scale = interpolate_svec3(&track->scales[ctrl->s_current],&track->scales[next],f);
                }

                if(ctrl->target_anim!=actor->anim_end){
                    all_done = false;
                    ctrl->blend_from = inter;
                    ctrl->blending = true;
                    ctrl->target_anim = actor->anim_end;
                    ctrl->t_current = 0;
                    ctrl->r_current = 0;
                    ctrl->s_current = 0;
                    ctrl->relative_frame = 0;
                }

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
 
                if(actor->animation_controller){
                    ANIM_CONTROLLER *ctrl = &actor->animation_controller[i];
                    ctrl->blend_from = rig->joints[i].init_trans;
                    ctrl->blending = true;
                    ctrl->t_current = 0;
                    ctrl->r_current = 0;
                    ctrl->s_current = 0;
                    ctrl->relative_frame = 0;
                }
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

    CONTROLLER_BUTTONS held = {0};

    for (uint8_t i = 0; i < 4; i++)
    {
        if(input[i].id != CONTROLLER_NONE){
            held.raw |= input[i].buttons.raw;
        }
    }

    int16_t turn = 0;

    if(held.left){
        turn -= 8;
    }
    if(held.right){
        turn += 8;
    }

    orbit_angle = (int16_t)((orbit_angle + turn * delta_frame) & 4095);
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
