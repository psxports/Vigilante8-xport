#include <string.h>

#include "object_classes.h"
#include "object_callback.h"
#include "ski_snow.h"

extern const OBJECT_HANDLER airgrave_air_grave_handler;
extern const OBJECT_HANDLER airgrave_b17_1_handler;
extern const OBJECT_HANDLER airgrave_control_tower_1_handler;
extern const OBJECT_HANDLER airgrave_crane_1_handler;
extern const OBJECT_HANDLER canynlnd_beam_up_handler;
extern const OBJECT_HANDLER canynlnd_boulder_l_handler;
extern const OBJECT_HANDLER canynlnd_canyn_lnd_handler;
extern const OBJECT_HANDLER canynlnd_overpass_1_handler;
extern const OBJECT_HANDLER casnocty_blimp_1_handler;
extern const OBJECT_HANDLER casnocty_burger_s_1_handler;
extern const OBJECT_HANDLER casnocty_burger_sign_1_handler;
extern const OBJECT_HANDLER casnocty_manhole_1_handler;
extern const OBJECT_HANDLER casnocty_palm1_1_handler;
extern const OBJECT_HANDLER casnocty_pelicana_1_handler;
extern const OBJECT_HANDLER casnocty_splash_s_r_handler;
extern const OBJECT_HANDLER casnocty_water_1_handler;
extern const OBJECT_HANDLER hoovrdam_arch_transf_handler;
extern const OBJECT_HANDLER hoovrdam_barracade_lg_1_handler;
extern const OBJECT_HANDLER hoovrdam_catwalk_1_handler;
extern const OBJECT_HANDLER hoovrdam_dam_lever_handler;
extern const OBJECT_HANDLER hoovrdam_hoovr_dam_handler;
extern const OBJECT_HANDLER hoovrdam_parking_meter_1_handler;
extern const OBJECT_HANDLER hoovrdam_pipe_out_1_handler;
extern const OBJECT_HANDLER hoovrdam_powe_plant_l_handler;
extern const OBJECT_HANDLER hoovrdam_rain_handler;
extern const OBJECT_HANDLER hoovrdam_splash_s_r_handler;
extern const OBJECT_HANDLER hoovrdam_transformer_1_handler;
extern const OBJECT_HANDLER level_default_handler;
extern const OBJECT_HANDLER main_pu_weapon_upgrade_handler;
extern const OBJECT_HANDLER main_saucer_1_handler;
extern const OBJECT_HANDLER main_sun_lens_flare_handler;
extern const OBJECT_HANDLER object_default_handler;
extern const OBJECT_HANDLER oilfield_oil_field_handler;
extern const OBJECT_HANDLER oilfield_oil_pump_1_handler;
extern const OBJECT_HANDLER oilfield_pipe_end_1_handler;
extern const OBJECT_HANDLER oilfield_pipe_gate_gate_1_handler;
extern const OBJECT_HANDLER oilfield_rig_1_handler;
extern const OBJECT_HANDLER oilfield_sphere_1_handler;
extern const OBJECT_HANDLER sandfact_factory_1_handler;
extern const OBJECT_HANDLER sandfact_factory_door_handler;
extern const OBJECT_HANDLER sandfact_m2_conveyor_handler;
extern const OBJECT_HANDLER sandfact_m2_elevator_1_handler;
extern const OBJECT_HANDLER sandfact_sand_fact_handler;
extern const OBJECT_HANDLER scrtbase_aurora_1_handler;
extern const OBJECT_HANDLER scrtbase_catwalk_1_handler;
extern const OBJECT_HANDLER scrtbase_fence_left_handler;
extern const OBJECT_HANDLER scrtbase_hq_1_handler;
extern const OBJECT_HANDLER scrtbase_m_silo_handler;
extern const OBJECT_HANDLER scrtbase_proto_saucer_handler;
extern const OBJECT_HANDLER scrtbase_radar_1_handler;
extern const OBJECT_HANDLER scrtbase_scrt_base_handler;
extern const OBJECT_HANDLER scrtbase_turret_1_handler;
extern const OBJECT_HANDLER ski_snow_handler;
extern const OBJECT_HANDLER skiresrt_ball_1_handler;
extern const OBJECT_HANDLER skiresrt_gondola_1_handler;
extern const OBJECT_HANDLER skiresrt_liftpole_1_handler;
extern const OBJECT_HANDLER skiresrt_liftstation_1_handler;
extern const OBJECT_HANDLER skiresrt_pine3_1_handler;
extern const OBJECT_HANDLER skiresrt_ski_resrt_handler;
extern const OBJECT_HANDLER skiresrt_snow_mach_1_handler;
extern const OBJECT_HANDLER skiresrt_stairs_1_handler;
extern const OBJECT_HANDLER vallyfrm_pump_1_handler;
extern const OBJECT_HANDLER vallyfrm_silo_1_handler;
extern const OBJECT_HANDLER vallyfrm_splash_s_r_handler;
extern const OBJECT_HANDLER vallyfrm_vally_frm_handler;
extern const OBJECT_HANDLER vallyfrm_w_wave_handler;
extern const OBJECT_HANDLER vallyfrm_windmill_1_handler;
extern const OBJECT_HANDLER wildwest_bonfire_1_handler;
extern const OBJECT_HANDLER wildwest_dust_devil_handler;
extern const OBJECT_HANDLER wildwest_gallow_1_handler;
extern const OBJECT_HANDLER wildwest_m1_warehouse_1_handler;
extern const OBJECT_HANDLER wildwest_m1train_coalcar_1_handler;
extern const OBJECT_HANDLER wildwest_m1train_engine_1_handler;
extern const OBJECT_HANDLER wildwest_m1train_flatbed_1_handler;
extern const OBJECT_HANDLER wildwest_shack_1_handler;
extern const OBJECT_HANDLER wildwest_t_bridge_1_handler;
extern const OBJECT_HANDLER wildwest_tumbleweed_1_handler;
extern const OBJECT_HANDLER wildwest_wild_west_handler;

extern const OBJECT_FACTORY airgrave_air_grave_factory;
extern const OBJECT_FACTORY airgrave_b17_1_factory;
extern const OBJECT_FACTORY airgrave_control_tower_1_factory;
extern const OBJECT_FACTORY airgrave_crane_1_factory;
extern const OBJECT_FACTORY canynlnd_beam_up_factory;
extern const OBJECT_FACTORY canynlnd_boulder_l_factory;
extern const OBJECT_FACTORY canynlnd_canyn_lnd_factory;
extern const OBJECT_FACTORY canynlnd_overpass_1_factory;
extern const OBJECT_FACTORY casnocty_blimp_1_factory;
extern const OBJECT_FACTORY casnocty_burger_s_1_factory;
extern const OBJECT_FACTORY casnocty_burger_sign_1_factory;
extern const OBJECT_FACTORY casnocty_manhole_1_factory;
extern const OBJECT_FACTORY casnocty_palm1_1_factory;
extern const OBJECT_FACTORY casnocty_pelicana_1_factory;
extern const OBJECT_FACTORY casnocty_splash_s_r_factory;
extern const OBJECT_FACTORY casnocty_water_1_factory;
extern const OBJECT_FACTORY hoovrdam_arch_transf_factory;
extern const OBJECT_FACTORY hoovrdam_barracade_lg_1_factory;
extern const OBJECT_FACTORY hoovrdam_catwalk_1_factory;
extern const OBJECT_FACTORY hoovrdam_dam_lever_factory;
extern const OBJECT_FACTORY hoovrdam_hoovr_dam_factory;
extern const OBJECT_FACTORY hoovrdam_parking_meter_1_factory;
extern const OBJECT_FACTORY hoovrdam_pipe_out_1_factory;
extern const OBJECT_FACTORY hoovrdam_powe_plant_l_factory;
extern const OBJECT_FACTORY hoovrdam_rain_factory;
extern const OBJECT_FACTORY hoovrdam_splash_s_r_factory;
extern const OBJECT_FACTORY hoovrdam_transformer_1_factory;
extern const OBJECT_FACTORY main_pu_weapon_upgrade_factory;
extern const OBJECT_FACTORY main_saucer_1_factory;
extern const OBJECT_FACTORY main_sun_lens_flare_factory;
extern const OBJECT_FACTORY oilfield_oil_field_factory;
extern const OBJECT_FACTORY oilfield_oil_pump_1_factory;
extern const OBJECT_FACTORY oilfield_pipe_end_1_factory;
extern const OBJECT_FACTORY oilfield_pipe_gate_gate_1_factory;
extern const OBJECT_FACTORY oilfield_rig_1_factory;
extern const OBJECT_FACTORY oilfield_sphere_1_factory;
extern const OBJECT_FACTORY sandfact_factory_1_factory;
extern const OBJECT_FACTORY sandfact_factory_door_factory;
extern const OBJECT_FACTORY sandfact_m2_conveyor_factory;
extern const OBJECT_FACTORY sandfact_m2_elevator_1_factory;
extern const OBJECT_FACTORY sandfact_sand_fact_factory;
extern const OBJECT_FACTORY scrtbase_aurora_1_factory;
extern const OBJECT_FACTORY scrtbase_catwalk_1_factory;
extern const OBJECT_FACTORY scrtbase_fence_left_factory;
extern const OBJECT_FACTORY scrtbase_hq_1_factory;
extern const OBJECT_FACTORY scrtbase_m_silo_factory;
extern const OBJECT_FACTORY scrtbase_proto_saucer_factory;
extern const OBJECT_FACTORY scrtbase_radar_1_factory;
extern const OBJECT_FACTORY scrtbase_scrt_base_factory;
extern const OBJECT_FACTORY scrtbase_turret_1_factory;
extern const OBJECT_FACTORY skiresrt_ball_1_factory;
extern const OBJECT_FACTORY skiresrt_gondola_1_factory;
extern const OBJECT_FACTORY skiresrt_liftpole_1_factory;
extern const OBJECT_FACTORY skiresrt_liftstation_1_factory;
extern const OBJECT_FACTORY skiresrt_pine3_1_factory;
extern const OBJECT_FACTORY skiresrt_ski_resrt_factory;
extern const OBJECT_FACTORY skiresrt_snow_mach_1_factory;
extern const OBJECT_FACTORY skiresrt_stairs_1_factory;
extern const OBJECT_FACTORY vallyfrm_pump_1_factory;
extern const OBJECT_FACTORY vallyfrm_silo_1_factory;
extern const OBJECT_FACTORY vallyfrm_splash_s_r_factory;
extern const OBJECT_FACTORY vallyfrm_vally_frm_factory;
extern const OBJECT_FACTORY vallyfrm_w_wave_factory;
extern const OBJECT_FACTORY vallyfrm_windmill_1_factory;
extern const OBJECT_FACTORY wildwest_bonfire_1_factory;
extern const OBJECT_FACTORY wildwest_dust_devil_factory;
extern const OBJECT_FACTORY wildwest_gallow_1_factory;
extern const OBJECT_FACTORY wildwest_m1_warehouse_1_factory;
extern const OBJECT_FACTORY wildwest_m1train_coalcar_1_factory;
extern const OBJECT_FACTORY wildwest_m1train_engine_1_factory;
extern const OBJECT_FACTORY wildwest_m1train_flatbed_1_factory;
extern const OBJECT_FACTORY wildwest_shack_1_factory;
extern const OBJECT_FACTORY wildwest_t_bridge_1_factory;
extern const OBJECT_FACTORY wildwest_tumbleweed_1_factory;
extern const OBJECT_FACTORY wildwest_wild_west_factory;

const OBJECT_CLASS object_default_class = {NULL, &object_default_handler};
const OBJECT_CLASS level_default_class = {NULL, &level_default_handler};

static const OBJECT_CLASS main_sun_lens_flare_class = {&main_sun_lens_flare_factory, &main_sun_lens_flare_handler};
static const OBJECT_CLASS main_saucer_1_class = {&main_saucer_1_factory, &main_saucer_1_handler};
static const OBJECT_CLASS main_pu_weapon_upgrade_class = {&main_pu_weapon_upgrade_factory, &main_pu_weapon_upgrade_handler};
static const OBJECT_CLASS airgrave_air_grave_class = {&airgrave_air_grave_factory, &airgrave_air_grave_handler};
static const OBJECT_CLASS airgrave_crane_1_class = {&airgrave_crane_1_factory, &airgrave_crane_1_handler};
static const OBJECT_CLASS airgrave_b17_1_class = {&airgrave_b17_1_factory, &airgrave_b17_1_handler};
static const OBJECT_CLASS airgrave_control_tower_1_class = {&airgrave_control_tower_1_factory, &airgrave_control_tower_1_handler};
static const OBJECT_CLASS canynlnd_canyn_lnd_class = {&canynlnd_canyn_lnd_factory, &canynlnd_canyn_lnd_handler};
static const OBJECT_CLASS canynlnd_boulder_l_class = {&canynlnd_boulder_l_factory, &canynlnd_boulder_l_handler};
static const OBJECT_CLASS canynlnd_beam_up_class = {&canynlnd_beam_up_factory, &canynlnd_beam_up_handler};
static const OBJECT_CLASS canynlnd_overpass_1_class = {&canynlnd_overpass_1_factory, &canynlnd_overpass_1_handler};
static const OBJECT_CLASS casnocty_burger_s_1_class = {&casnocty_burger_s_1_factory, &casnocty_burger_s_1_handler};
static const OBJECT_CLASS casnocty_palm1_1_class = {&casnocty_palm1_1_factory, &casnocty_palm1_1_handler};
static const OBJECT_CLASS casnocty_burger_sign_1_class = {&casnocty_burger_sign_1_factory, &casnocty_burger_sign_1_handler};
static const OBJECT_CLASS casnocty_manhole_1_class = {&casnocty_manhole_1_factory, &casnocty_manhole_1_handler};
static const OBJECT_CLASS casnocty_blimp_1_class = {&casnocty_blimp_1_factory, &casnocty_blimp_1_handler};
static const OBJECT_CLASS casnocty_splash_s_r_class = {&casnocty_splash_s_r_factory, &casnocty_splash_s_r_handler};
static const OBJECT_CLASS casnocty_water_1_class = {&casnocty_water_1_factory, &casnocty_water_1_handler};
static const OBJECT_CLASS casnocty_pelicana_1_class = {&casnocty_pelicana_1_factory, &casnocty_pelicana_1_handler};
static const OBJECT_CLASS hoovrdam_splash_s_r_class = {&hoovrdam_splash_s_r_factory, &hoovrdam_splash_s_r_handler};
static const OBJECT_CLASS hoovrdam_rain_class = {&hoovrdam_rain_factory, &hoovrdam_rain_handler};
static const OBJECT_CLASS hoovrdam_hoovr_dam_class = {&hoovrdam_hoovr_dam_factory, &hoovrdam_hoovr_dam_handler};
static const OBJECT_CLASS hoovrdam_parking_meter_1_class = {&hoovrdam_parking_meter_1_factory, &hoovrdam_parking_meter_1_handler};
static const OBJECT_CLASS hoovrdam_arch_transf_class = {&hoovrdam_arch_transf_factory, &hoovrdam_arch_transf_handler};
static const OBJECT_CLASS hoovrdam_transformer_1_class = {&hoovrdam_transformer_1_factory, &hoovrdam_transformer_1_handler};
static const OBJECT_CLASS hoovrdam_powe_plant_l_class = {&hoovrdam_powe_plant_l_factory, &hoovrdam_powe_plant_l_handler};
static const OBJECT_CLASS hoovrdam_dam_lever_class = {&hoovrdam_dam_lever_factory, &hoovrdam_dam_lever_handler};
static const OBJECT_CLASS hoovrdam_pipe_out_1_class = {&hoovrdam_pipe_out_1_factory, &hoovrdam_pipe_out_1_handler};
static const OBJECT_CLASS hoovrdam_barracade_lg_1_class = {&hoovrdam_barracade_lg_1_factory, &hoovrdam_barracade_lg_1_handler};
static const OBJECT_CLASS hoovrdam_catwalk_1_class = {&hoovrdam_catwalk_1_factory, &hoovrdam_catwalk_1_handler};
static const OBJECT_CLASS oilfield_oil_field_class = {&oilfield_oil_field_factory, &oilfield_oil_field_handler};
static const OBJECT_CLASS oilfield_rig_1_class = {&oilfield_rig_1_factory, &oilfield_rig_1_handler};
static const OBJECT_CLASS oilfield_pipe_end_1_class = {&oilfield_pipe_end_1_factory, &oilfield_pipe_end_1_handler};
static const OBJECT_CLASS oilfield_oil_pump_1_class = {&oilfield_oil_pump_1_factory, &oilfield_oil_pump_1_handler};
static const OBJECT_CLASS oilfield_sphere_1_class = {&oilfield_sphere_1_factory, &oilfield_sphere_1_handler};
static const OBJECT_CLASS oilfield_pipe_gate_gate_1_class = {&oilfield_pipe_gate_gate_1_factory, &oilfield_pipe_gate_gate_1_handler};
static const OBJECT_CLASS sandfact_sand_fact_class = {&sandfact_sand_fact_factory, &sandfact_sand_fact_handler};
static const OBJECT_CLASS sandfact_m2_elevator_1_class = {&sandfact_m2_elevator_1_factory, &sandfact_m2_elevator_1_handler};
static const OBJECT_CLASS sandfact_m2_conveyor_class = {&sandfact_m2_conveyor_factory, &sandfact_m2_conveyor_handler};
static const OBJECT_CLASS sandfact_factory_1_class = {&sandfact_factory_1_factory, &sandfact_factory_1_handler};
static const OBJECT_CLASS sandfact_factory_door_class = {&sandfact_factory_door_factory, &sandfact_factory_door_handler};
static const OBJECT_CLASS scrtbase_scrt_base_class = {&scrtbase_scrt_base_factory, &scrtbase_scrt_base_handler};
static const OBJECT_CLASS scrtbase_radar_1_class = {&scrtbase_radar_1_factory, &scrtbase_radar_1_handler};
static const OBJECT_CLASS scrtbase_fence_left_class = {&scrtbase_fence_left_factory, &scrtbase_fence_left_handler};
static const OBJECT_CLASS scrtbase_turret_1_class = {&scrtbase_turret_1_factory, &scrtbase_turret_1_handler};
static const OBJECT_CLASS scrtbase_m_silo_class = {&scrtbase_m_silo_factory, &scrtbase_m_silo_handler};
static const OBJECT_CLASS scrtbase_hq_1_class = {&scrtbase_hq_1_factory, &scrtbase_hq_1_handler};
static const OBJECT_CLASS scrtbase_aurora_1_class = {&scrtbase_aurora_1_factory, &scrtbase_aurora_1_handler};
static const OBJECT_CLASS scrtbase_catwalk_1_class = {&scrtbase_catwalk_1_factory, &scrtbase_catwalk_1_handler};
static const OBJECT_CLASS scrtbase_proto_saucer_class = {&scrtbase_proto_saucer_factory, &scrtbase_proto_saucer_handler};
static const OBJECT_CLASS skiresrt_snow_flake_class = {&ski_snow_factory, &ski_snow_handler};
static const OBJECT_CLASS skiresrt_ski_resrt_class = {&skiresrt_ski_resrt_factory, &skiresrt_ski_resrt_handler};
static const OBJECT_CLASS skiresrt_gondola_1_class = {&skiresrt_gondola_1_factory, &skiresrt_gondola_1_handler};
static const OBJECT_CLASS skiresrt_liftpole_1_class = {&skiresrt_liftpole_1_factory, &skiresrt_liftpole_1_handler};
static const OBJECT_CLASS skiresrt_liftstation_1_class = {&skiresrt_liftstation_1_factory, &skiresrt_liftstation_1_handler};
static const OBJECT_CLASS skiresrt_snow_mach_1_class = {&skiresrt_snow_mach_1_factory, &skiresrt_snow_mach_1_handler};
static const OBJECT_CLASS skiresrt_stairs_1_class = {&skiresrt_stairs_1_factory, &skiresrt_stairs_1_handler};
static const OBJECT_CLASS skiresrt_ball_1_class = {&skiresrt_ball_1_factory, &skiresrt_ball_1_handler};
static const OBJECT_CLASS skiresrt_pine3_1_class = {&skiresrt_pine3_1_factory, &skiresrt_pine3_1_handler};
static const OBJECT_CLASS vallyfrm_splash_s_r_class = {&vallyfrm_splash_s_r_factory, &vallyfrm_splash_s_r_handler};
static const OBJECT_CLASS vallyfrm_vally_frm_class = {&vallyfrm_vally_frm_factory, &vallyfrm_vally_frm_handler};
static const OBJECT_CLASS vallyfrm_windmill_1_class = {&vallyfrm_windmill_1_factory, &vallyfrm_windmill_1_handler};
static const OBJECT_CLASS vallyfrm_silo_1_class = {&vallyfrm_silo_1_factory, &vallyfrm_silo_1_handler};
static const OBJECT_CLASS vallyfrm_w_wave_class = {&vallyfrm_w_wave_factory, &vallyfrm_w_wave_handler};
static const OBJECT_CLASS vallyfrm_pump_1_class = {&vallyfrm_pump_1_factory, &vallyfrm_pump_1_handler};
static const OBJECT_CLASS wildwest_wild_west_class = {&wildwest_wild_west_factory, &wildwest_wild_west_handler};
static const OBJECT_CLASS wildwest_shack_1_class = {&wildwest_shack_1_factory, &wildwest_shack_1_handler};
static const OBJECT_CLASS wildwest_t_bridge_1_class = {&wildwest_t_bridge_1_factory, &wildwest_t_bridge_1_handler};
static const OBJECT_CLASS wildwest_m1_warehouse_1_class = {&wildwest_m1_warehouse_1_factory, &wildwest_m1_warehouse_1_handler};
static const OBJECT_CLASS wildwest_bonfire_1_class = {&wildwest_bonfire_1_factory, &wildwest_bonfire_1_handler};
static const OBJECT_CLASS wildwest_gallow_1_class = {&wildwest_gallow_1_factory, &wildwest_gallow_1_handler};
static const OBJECT_CLASS wildwest_m1train_engine_1_class = {&wildwest_m1train_engine_1_factory, &wildwest_m1train_engine_1_handler};
static const OBJECT_CLASS wildwest_m1train_coalcar_1_class = {&wildwest_m1train_coalcar_1_factory, &wildwest_m1train_coalcar_1_handler};
static const OBJECT_CLASS wildwest_m1train_flatbed_1_class = {&wildwest_m1train_flatbed_1_factory, &wildwest_m1train_flatbed_1_handler};
static const OBJECT_CLASS wildwest_dust_devil_class = {&wildwest_dust_devil_factory, &wildwest_dust_devil_handler};
static const OBJECT_CLASS wildwest_tumbleweed_1_class = {&wildwest_tumbleweed_1_factory, &wildwest_tumbleweed_1_handler};

static const OBJECT_CLASS_NAME main_names[] = {
    {"SunLensFlare", &main_sun_lens_flare_class}, {"saucer_1", &main_saucer_1_class}, {"PU_WeaponUpgrade", &main_pu_weapon_upgrade_class}, {"PU_RadarJammer", &main_pu_weapon_upgrade_class}, {"PU_Shield", &main_pu_weapon_upgrade_class}, {"PU_Health", &main_pu_weapon_upgrade_class}, {"I_RocktL", &main_pu_weapon_upgrade_class}, {"I_MisslL", &main_pu_weapon_upgrade_class}, {"I_Cannon", &main_pu_weapon_upgrade_class}, {"I_Mortar", &main_pu_weapon_upgrade_class}, {"I_MineDr", &main_pu_weapon_upgrade_class}, {"I_Special", &main_pu_weapon_upgrade_class}, {"I_Surprise", &main_pu_weapon_upgrade_class},
};

const OBJECT_CLASS_TABLE object_main_classes = {main_names, sizeof(main_names) / sizeof(*main_names)};

static const OBJECT_CLASS_NAME airgrave_names[] = {
    {"AirGrave", &airgrave_air_grave_class},
    {"Crane_1", &airgrave_crane_1_class},
    {"b17_1", &airgrave_b17_1_class},
    {"control_tower_1", &airgrave_control_tower_1_class},
};

static const OBJECT_CLASS_TABLE airgrave_classes = {airgrave_names, sizeof(airgrave_names) / sizeof(*airgrave_names)};

static const OBJECT_CLASS_NAME canynlnd_names[] = {
    {"CanynLnd", &canynlnd_canyn_lnd_class}, {"boulder_L", &canynlnd_boulder_l_class}, {"BeamUp", &canynlnd_beam_up_class}, {"overpass_1", &canynlnd_overpass_1_class}, {"bridge_1", &canynlnd_overpass_1_class},
};

static const OBJECT_CLASS_TABLE canynlnd_classes = {canynlnd_names, sizeof(canynlnd_names) / sizeof(*canynlnd_names)};

static const OBJECT_CLASS_NAME casnocty_names[] = {
    {"BurgerS_1", &casnocty_burger_s_1_class}, {"palm1_1", &casnocty_palm1_1_class}, {"Burger_sign_1", &casnocty_burger_sign_1_class}, {"manhole_1", &casnocty_manhole_1_class}, {"blimp_1", &casnocty_blimp_1_class}, {"SplashS_R", &casnocty_splash_s_r_class}, {"water_1", &casnocty_water_1_class}, {"pelicana_1", &casnocty_pelicana_1_class}, {"saharan_1", &casnocty_pelicana_1_class},
};

static const OBJECT_CLASS_TABLE casnocty_classes = {casnocty_names, sizeof(casnocty_names) / sizeof(*casnocty_names)};

static const OBJECT_CLASS_NAME hoovrdam_names[] = {
    {"SplashS_R", &hoovrdam_splash_s_r_class}, {"Rain", &hoovrdam_rain_class}, {"HoovrDam", &hoovrdam_hoovr_dam_class}, {"parking_meter_1", &hoovrdam_parking_meter_1_class}, {"ArchTransf", &hoovrdam_arch_transf_class}, {"transformer_1", &hoovrdam_transformer_1_class}, {"tranformer_casing_1", &hoovrdam_transformer_1_class}, {"PowePlant_L", &hoovrdam_powe_plant_l_class}, {"PowePlant_R", &hoovrdam_powe_plant_l_class}, {"Dam_Lever", &hoovrdam_dam_lever_class}, {"PipeOut_1", &hoovrdam_pipe_out_1_class}, {"barracade_lg_1", &hoovrdam_barracade_lg_1_class}, {"Catwalk_1", &hoovrdam_catwalk_1_class},
};

static const OBJECT_CLASS_TABLE hoovrdam_classes = {hoovrdam_names, sizeof(hoovrdam_names) / sizeof(*hoovrdam_names)};

static const OBJECT_CLASS_NAME oilfield_names[] = {
    {"OilField", &oilfield_oil_field_class}, {"rig_1", &oilfield_rig_1_class}, {"pipe_end_1", &oilfield_pipe_end_1_class}, {"OilPump_1", &oilfield_oil_pump_1_class}, {"sphere_1", &oilfield_sphere_1_class}, {"pipe_gateGATE_1", &oilfield_pipe_gate_gate_1_class},
};

static const OBJECT_CLASS_TABLE oilfield_classes = {oilfield_names, sizeof(oilfield_names) / sizeof(*oilfield_names)};

static const OBJECT_CLASS_NAME sandfact_names[] = {
    {"SandFact", &sandfact_sand_fact_class}, {"M2_elevator_1", &sandfact_m2_elevator_1_class}, {"M2_Conveyor", &sandfact_m2_conveyor_class}, {"factory_1", &sandfact_factory_1_class}, {"factory_door", &sandfact_factory_door_class},
};

static const OBJECT_CLASS_TABLE sandfact_classes = {sandfact_names, sizeof(sandfact_names) / sizeof(*sandfact_names)};

static const OBJECT_CLASS_NAME scrtbase_names[] = {
    {"ScrtBase", &scrtbase_scrt_base_class}, {"radar_1", &scrtbase_radar_1_class}, {"fence_left", &scrtbase_fence_left_class}, {"fence_right", &scrtbase_fence_left_class}, {"turret_1", &scrtbase_turret_1_class}, {"MSilo", &scrtbase_m_silo_class}, {"hq_1", &scrtbase_hq_1_class}, {"aurora_1", &scrtbase_aurora_1_class}, {"catwalk_1", &scrtbase_catwalk_1_class}, {"protoSaucer", &scrtbase_proto_saucer_class},
};

static const OBJECT_CLASS_TABLE scrtbase_classes = {scrtbase_names, sizeof(scrtbase_names) / sizeof(*scrtbase_names)};

static const OBJECT_CLASS_NAME skiresrt_names[] = {
    {"SnowFlake", &skiresrt_snow_flake_class}, {"SkiResrt", &skiresrt_ski_resrt_class}, {"gondola_1", &skiresrt_gondola_1_class}, {"liftpole_1", &skiresrt_liftpole_1_class}, {"liftstation_1", &skiresrt_liftstation_1_class}, {"snow_mach_1", &skiresrt_snow_mach_1_class}, {"stairs_1", &skiresrt_stairs_1_class}, {"Ball_1", &skiresrt_ball_1_class}, {"Ball_2", &skiresrt_ball_1_class}, {"pine3_1", &skiresrt_pine3_1_class},
};

static const OBJECT_CLASS_TABLE skiresrt_classes = {skiresrt_names, sizeof(skiresrt_names) / sizeof(*skiresrt_names)};

static const OBJECT_CLASS_NAME vallyfrm_names[] = {
    {"SplashS_R", &vallyfrm_splash_s_r_class}, {"VallyFrm", &vallyfrm_vally_frm_class}, {"Windmill_1", &vallyfrm_windmill_1_class}, {"silo_1", &vallyfrm_silo_1_class}, {"WWave", &vallyfrm_w_wave_class}, {"pump_1", &vallyfrm_pump_1_class},
};

static const OBJECT_CLASS_TABLE vallyfrm_classes = {vallyfrm_names, sizeof(vallyfrm_names) / sizeof(*vallyfrm_names)};

static const OBJECT_CLASS_NAME wildwest_names[] = {
    {"WildWest", &wildwest_wild_west_class}, {"Shack_1", &wildwest_shack_1_class}, {"TBridge_1", &wildwest_t_bridge_1_class}, {"M1_warehouse_1", &wildwest_m1_warehouse_1_class}, {"bonfire_1", &wildwest_bonfire_1_class}, {"Gallow_1", &wildwest_gallow_1_class}, {"hotel_1", &wildwest_gallow_1_class}, {"M1depot_1", &wildwest_gallow_1_class}, {"M1train_engine_1", &wildwest_m1train_engine_1_class}, {"M1train_coalcar_1", &wildwest_m1train_coalcar_1_class}, {"M1train_flatbed_1", &wildwest_m1train_flatbed_1_class}, {"dustDevil", &wildwest_dust_devil_class}, {"tumbleweed_1", &wildwest_tumbleweed_1_class},
};

static const OBJECT_CLASS_TABLE wildwest_classes = {wildwest_names, sizeof(wildwest_names) / sizeof(*wildwest_names)};

const OBJECT_CLASS *object_class_find(const OBJECT_CLASS_TABLE *table, const char *name)
{
    uint32 idx;
    if (table == NULL)
        return NULL;
    for (idx = 0; idx < table->count; ++idx)
        if (strcmp(table->entries[idx].name, name) == 0)
            return table->entries[idx].object_class;
    return NULL;
}

static uint32 object_class_file_equal(const char *actual, const char *expected)
{
    uint8 ch;
    do
    {
        ch = *actual++;
        if (ch >= 'A' && ch <= 'Z')
            ch += 'a' - 'A';
        if (ch != (uint8)*expected++)
            return 0;
    } while (ch != 0);
    return 1;
}

const OBJECT_CLASS_TABLE *object_class_table_for_level(const char *path)
{
    const char *name = path, *cursor;
    uint32 idx;

    static const struct
    {
        const char *name;
        const OBJECT_CLASS_TABLE *table;
    } levels[] = {
        {"airgrave.dll", &airgrave_classes}, {"canynlnd.dll", &canynlnd_classes}, {"casnocty.dll", &casnocty_classes}, {"hoovrdam.dll", &hoovrdam_classes}, {"oilfield.dll", &oilfield_classes}, {"sandfact.dll", &sandfact_classes}, {"scrtbase.dll", &scrtbase_classes}, {"skiresrt.dll", &skiresrt_classes}, {"vallyfrm.dll", &vallyfrm_classes}, {"wildwest.dll", &wildwest_classes},
    };

    if (path == NULL)
        return NULL;
    for (cursor = path; *cursor != 0; ++cursor)
        if (*cursor == '/' || *cursor == '\\')
            name = cursor + 1;
    for (idx = 0; idx < sizeof(levels) / sizeof(*levels); ++idx)
        if (object_class_file_equal(name, levels[idx].name))
            return levels[idx].table;
    return NULL;
}

static uint32 object_model_flags_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    if (object->factory == &canynlnd_overpass_1_factory)
    {
        FUNCTION_MARKER(0x00001274, "CANYNLND.DLL");
    }
    else if (object->factory == &casnocty_burger_s_1_factory)
    {
        FUNCTION_MARKER(0x0000013C, "CASNOCTY.DLL");
    }
    else if (object->factory == &hoovrdam_catwalk_1_factory)
    {
        FUNCTION_MARKER(0x00001B5C, "HOOVRDAM.DLL");
    }
    else if (object->factory == &wildwest_m1_warehouse_1_factory)
    {
        FUNCTION_MARKER(0x000004A0, "WILDWEST.DLL");
    }
    if (mode == 1)
    {
        XASSERT(object->model != NULL);
        object->model->render_flags = 20;
        object->handler = &object_default_handler;
    }
    return 0;
}

const OBJECT_FACTORY canynlnd_overpass_1_factory = {&object_base_type, NULL};
const OBJECT_HANDLER canynlnd_overpass_1_handler = {object_model_flags_callback};
const OBJECT_FACTORY casnocty_burger_s_1_factory = {&object_base_type, NULL};
const OBJECT_HANDLER casnocty_burger_s_1_handler = {object_model_flags_callback};
const OBJECT_FACTORY hoovrdam_catwalk_1_factory = {&object_base_type, NULL};
const OBJECT_HANDLER hoovrdam_catwalk_1_handler = {object_model_flags_callback};
const OBJECT_FACTORY wildwest_m1_warehouse_1_factory = {&object_base_type, NULL};
const OBJECT_HANDLER wildwest_m1_warehouse_1_handler = {object_model_flags_callback};
