#ifndef V8_BATCH_H
    #define V8_BATCH_H

    #include "psx.h"

typedef void (*V8LoadColorCallback)(uint32 base, uint32 color, uint32 primitive, uint32 vertex, uint32 normal);

void v8_native_vehicle_message(char *message, uint32 count);
uint32 sub_8002D494(uint32 object, uint32 input);
uint32 sub_8002CCE8(uint32 object, uint32 mask);
uint32 sub_8001B270(uint32 object, uint32 primitive_context);

void v8_native_2A25C(sint32 x, sint32 y, uint32 *ordering);

void v8_native_collision_height_rotate(const uint8 *matrix, sint32 *vector, uint32 transpose);

uint32 v8_native_cd_ready_register(uint32 guest_callback);
uint32 sub_80043FF0(uint32 enabled, uint32 mask);
sint16 *sub_80016BD8(sint16 *normal, uint32 first, uint32 second);
void sub_8003E598(uint32 object, uint32 model);
uint32 sub_80012068(uint32 lane, uint32 strength, uint32 secondary, uint32 duration);
uint32 v8_native_object_callback3(uint32 callback, uint32 object, uint32 mode, uint32 value);

uint32 sub_8001B49C(uint32 object, uint32 index, uint32 incoming_s1);
uint32 sub_8001EC48(uint32 object);
uint32 sub_8002EA94(uint32 object, uint32 clear);
uint32 sub_800432D0(uint32 position, uint32 destination);
uint32 sub_8002D82C(uint32 object, uint32 contact);
uint32 sub_8002F998(uint32 object, uint32 incoming_sp, uint32 incoming_ra);
uint32 sub_80030C08(uint32 object);
uint32 sub_80016A20(uint32 vector);
MATRIX *v8_native_1D68C_carrier(MATRIX *destination, uint32 object, uint32 descriptor, uint32 *post_a3);

uint32 v8_native_1DB54_host(const sint32 *position, uint32 bound);
uint32 v8_native_3FEA8_host(const sint32 *position, uint32 color);
uint32 sub_8003FD24(uint32 position, uint32 kind);

uint32 sub_80044EFC(uint32 destination, uint32 value, uint32 count);

uint32 sub_8001AAA8(uint32 resource, uint32 descriptor, uint32 bytes);
uint32 v8_native_3F0B4_host(uint32 resource, uint32 index, const MATRIX *matrix);

uint32 v8_native_43358_matrix(const MATRIX *matrix, uint32 source, uint32 destination);

uint32 v8_native_1BE5C(uint32 model, const MATRIX *matrix, uint32 ordering_table);
uint32 v8_native_1BE5C_host_ordering(uint32 model, const MATRIX *matrix, uint32 *ordering);

uint32 sub_8002A350(uint32 object, uint32 mode, uint32 kind, uint32 table);

uint32 sub_8001AA38(uint32 object);
uint32 sub_8001884C(uint32 descriptor);

uint32 sub_80020658(uint32 list);
void sub_80020540(uint32 object, uint32 incoming_v0);

uint32 v8_native_2123C_count(uint32 tree, uint32 *counts);

uint32 sub_800210A4(uint32 tree, uint32 object);

uint32 sub_800203FC(uint32 object);

uint32 v8_native_16FA8_host(uint32 output, const sint16 *normal);

uint32 sub_800185CC(uint32 parsed, uint32 image);
uint32 v8_native_185CC_host(uint32 *parsed, uint32 image);

uint32 sub_80018530(uint32 x, uint32 y);
uint32 sub_8001DB54(uint32 position, uint32 bound);

uint32 sub_800190D8(uint32 object);

uint32 sub_80045004(uint32 bytes);

uint32 sub_800407B4(uint32 asset, uint32 kind, uint32 definition);
uint32 sub_80042EF0(uint32 state, uint32 source, uint32 target, uint32 range, uint32 flags);
uint32 sub_800430A0(uint32 object, uint32 state, uint32 step);

uint32 sub_80042CDC(uint32 position, sint32 filter);
uint32 sub_80042724(uint32 curve, uint32 position, sint32 *subcurve);
uint32 sub_80042390(uint32 curve, sint32 parameter, uint32 position, VECTOR *direction);
uint32 sub_80042698(uint32 curve, uint32 direction);
uint32 sub_8003FF28(uint32 object);

uint32 sub_80045134(uint32 allocation, uint32 bytes);
uint32 sub_80021C6C(uint32 source);
uint32 sub_80021D6C(uint32 kind);
uint32 sub_8002C4BC(uint32 object);

typedef struct
{
    uint32 object;
    uint32 first_shape;
    uint32 second_shape;
    uint32 first_object;
    uint32 second_object;
    sint32 point[3];
    SVECTOR world_normal;
    SVECTOR local_normal;
    sint32 depth;
} V8_CONTACT;

void v8_native_1F974(uint32 object, uint32 contact, V8_CONTACT *destination);
uint32 sub_80017594(uint32 object, uint32 impulse, uint32 point);
uint32 v8_native_17594_point(uint32 object, const sint32 *impulse, const sint32 *point);
uint32 apply_vehicle_damage_at_host_point(uint32 object, sint32 damage, const sint32 *point, uint32 mode);
uint32 v8_native_40234(const sint32 *point, uint32 incoming_s1);
uint32 v8_native_447E8(uint32 voice, uint32 table, uint32 sample, const sint32 *point);
uint32 sub_800217E0(uint32 object);
uint32 sub_8001D564(uint32 object);
void sub_800204DC(uint32 object);
uint32 sub_8004445C(uint32 voice, uint32 table, uint32 sample);
uint32 sub_800443C8(uint32 voice, uint32 table, uint32 sample, uint32 volume, uint32 incoming_v0);
uint32 sub_8002C6FC(uint32 object, sint32 damage, uint32 point, uint32 mode);
uint32 sub_8002C018(uint32 object);
uint32 sub_8002BD84(uint32 object);
uint32 sub_8002BE84(uint32 object);
sint64 sub_80017240(uint32 vector, uint32 normal);
sint64 v8_native_17240_host(const sint32 *vector, const SVECTOR *normal);

sint64 v8_native_17240(const sint32 *vector, uint32 normal);
uint32 v8_native_17594(uint32 object, const sint32 *impulse, uint32 point);
uint32 sub_80017BA8(uint32 object, uint32 contact);
uint32 sub_80022320(uint32 object, uint32 damage);

sint32 *v8_native_43358_guest(uint32 matrix, uint32 source, sint32 *destination);
void v8_native_transform_long(uint32 matrix, uint32 vector, const sint32 *host_input, uint32 *destination);
void v8_native_43408(uint32 matrix, uint32 vector, uint32 *destination);
uint32 sub_800255F4(uint32 x, uint32 z);
uint32 sub_800200B8(uint32 list, uint32 callback, uint32 value, uint32 incoming_v0);
uint32 v8_native_3FD24(const sint32 *position, uint32 kind);
void play_positional_sound_host(uint32 voice, uint32 table, uint32 sample, const sint32 *position);
void inverse_rotate_host_vector(uint32 matrix, const sint32 *source, sint32 *destination);
uint32 v8_native_173FC(uint32 object, const sint32 *force, const sint32 *torque);
void sub_800439B8(uint32 matrix, uint32 x, uint32 y, uint32 z);
void v8_native_inverse_transform(uint32 matrix, uint32 source, sint32 *destination);
uint32 sub_80016AAC(uint32 first, uint32 second);
uint32 sub_80031300(uint32 owner, uint32 weapon, uint32 kind, uint32 bytes, uint32 effect);
uint32 sub_8001AF48(uint32 object, uint32 incoming_v0);
uint32 sub_8002C3AC(uint32 object);

uint32 v8_native_vector_length_host(const sint32 *vector);
sint16 *sub_80016B08(const sint32 *vector, sint16 *normal);
SVECTOR *v8_native_4316C(uint32 source, SVECTOR *destination);
SVECTOR *v8_native_4316C_host(const SVECTOR *source, SVECTOR *destination);
uint32 sub_80016988(uint32 vertex);
uint32 sub_80102BD4(const uint32 *points, uint32 terrain, uint32 flags);
sint16 *sub_80025800(sint32 x, sint32 z, sint16 *output);
uint32 sub_80105CA4(uint32 stream, uint32 rectangle, uint32 clip, uint32 flags);
uint32 sub_8010D7C4(uint32 stream, uint32 rectangle, uint32 clip, uint32 flags);
uint32 v8_native_load_5CA4(uint32 stream, const PSX_RECT *rectangle, uint32 guest_clip, const PSX_RECT *host_clip, uint32 flags);

uint32 sub_800116F4(uint32 bytes);
uint32 sub_80015948(uint32 path);
uint32 sub_80044C44(uint32 destination, uint32 source, uint32 count);
uint32 sub_80019010(uint32 object, uint32 mode);
uint32 sub_800128BC(void);
sint32 sub_80043BB4(void);
uint32 sub_80043CE0(uint32 track);
uint32 sub_80043A74(void);
void sub_8001A0AC(uint32 rectangle, uint32 color);
void sub_80019A58(uint32 object, uint32 text, uint32 rectangle, uint32 flags, uint32 incoming_s2, uint32 incoming_s3);
uint32 sub_80017FD4(uint32 clear);
void sub_80019960(uint32 font, uint32 text, uint32 x, uint32 y);
uint32 v8_native_19138_host(uint32 object, const uint8 *text);
void v8_native_19960_host(uint32 object, const uint8 *text, uint32 x, uint32 y);
void v8_native_19A58_host(uint32 object, const uint8 *text, const PSX_RECT *rectangle, uint32 flags, uint32 incoming_s2, uint32 incoming_s3);
uint32 sub_80011BE4(uint32 destination);
uint32 sub_80011C58(uint32 source);
void sub_8001714C(uint32 counter);
uint32 sub_80052544(uint32 text);
uint32 sub_800191E0(uint32 font, uint32 text);
uint32 sub_80019458(uint32 font, uint32 text, uint32 x, uint32 y);
uint32 v8_native_19458_host(uint32 font, const uint8 *text, uint32 x, uint32 y);

/* src/batch_2.c */
uint32 sub_8001719C(void);
uint32 sub_80101294(uint32 character);
uint32 sub_801012F8(uint32 base);
uint32 sub_80101704(uint32 base, const uint8 *password);
sint32 sub_80101958(uint32 base, const uint8 *password);
uint32 sub_8010BFA4(uint32 base, uint32 incoming_input);
uint32 sub_800197F4(uint32 font, uint32 text, uint32 rectangle, uint32 flags, uint32 incoming_t0, uint32 incoming_s1);
uint32 sub_80102BDC(uint32 base, uint32 excluded);
void sub_8010DC5C(uint32 base, uint32 asset, uint32 x, uint32 y, uint32 destination, uint32 flags);
void sub_801042D4(uint32 base, uint32 resource, uint32 excluded, uint32 count, uint32 rectangles);
void sub_8010DBF0(uint32 base, uint32 asset, uint32 flags);
uint32 sub_80105660(uint32 base, uint32 excluded);
uint32 sub_801063E4(uint32 base, uint32 excluded);
uint32 sub_8010063C(uint32 source);
uint32 sub_80100594(uint32 source, uint32 incoming_s1);
uint8 *v8_asset_file_read(const char *filename, uint32 *bytes);
uint32 v8_asset_load_file(const char *filename);
uint32 v8_asset_load_file_guest(uint32 filename);
sint32 v8_asset_stream_open_guest(uint32 filename);
sint32 v8_asset_stream_open(const char *filename);
sint32 v8_asset_stream_active(void);
sint32 v8_asset_stream_read_host(void *destination, uint32 bytes);
sint32 v8_asset_stream_read_guest(uint32 destination, uint32 bytes);
sint32 v8_asset_stream_seek(uint32 position, uint32 relative);
void v8_asset_stream_close(void);
uint32 sub_80015BE4(void);
uint32 sub_8001FDE8(uint32 list);
uint32 sub_80023B40(void);
uint32 sub_8002D44C(uint32 object);
uint32 sub_80019CBC(uint32 record, const char *text, uint32 x, uint32 y);
uint32 sub_800129E8(uint32 player, const char *message);
uint32 sub_8003CEE0(uint32 mask, uint32 position, const sint32 *velocity, uint32 incoming_v1);
uint32 sub_80022120(uint32 object);
uint32 sub_8003CD0C(uint32 object, uint32 mode);
uint32 sub_80031DFC(uint32 weapon, uint32 owner, sint16 kind);

/* src/batch_1.c */
uint32 sub_8002002C(uint32 list, uint32 event, uint32 value, uint32 incoming_v0);
uint32 sub_800211A4(uint32 tree, uint32 event, uint32 value);
uint32 sub_80021924(uint32 event, uint32 value, uint32 incoming_v0);
uint32 sub_80024520(const PSX_RECT *rectangle, uint32 flags, uint32 tree, uint32 x, uint32 z, sint32 size);
uint32 sub_80024718(const PSX_RECT *rectangle, uint32 flags);
uint32 sub_8002239C(uint32 object, uint32 collision);
uint32 sub_801019D8(uint32 object, uint32 mode, uint32 value);
uint32 sub_80102094(uint32 module, uint32 object, uint32 mode, uint32 value);
uint32 sub_8003DC10(uint32 state);
uint32 sub_8003DFFC(uint32 output, uint32 state, uint32 ticks);
uint32 sub_8003DFD8(uint32 state, uint32 incoming_v0);
uint32 sub_8003DFB0(uint32 state, uint32 points);
uint32 sub_8003DBB0(uint32 camera, uint32 points);
uint32 sub_80101464_SKIRESRT(uint32 module, uint32 object, uint32 mode, uint32 value);
MATRIX *sub_8001B07C(MATRIX *destination, uint32 descriptor);
sint32 v8_save_profile(void);
sint32 v8_load_profile(void);
void v8_native_1A0AC(const PSX_RECT *rectangle, uint32 color);
uint32 sub_801072EC(uint32 base, uint32 active, uint32 selected);
void sub_80107470(uint32 base, uint32 count, uint32 text);
uint32 sub_80107510(uint32 base, uint32 selected);
uint32 sub_8010754C(uint32 base, uint32 selected, uint32 count, uint32 text);
void sub_8010C1C4(uint32 base);
uint32 sub_80108348(uint32 base, uint32 active);
void sub_8010A070(void);
uint32 sub_8010A0D4(uint32 base, uint32 active);
uint32 sub_801097E0(uint32 base, uint32 active);
uint32 sub_80108830(uint32 table, sint32 minimum, sint32 center, sint32 maximum);
uint32 sub_801088B4(uint32 base, uint32 active, uint32 player);
uint32 sub_80018C14(uint8 *packet, uint32 flags);
void sub_80107584(uint32 x0, uint32 y0, uint32 x1, uint32 y1);
void sub_80107668(uint32 rectangle);
uint32 v8_shell_lzc(uint32 flags);
uint32 sub_801076C0(uint32 base, uint32 mode, uint32 repeat_seed);

/* src/batch_3.c */
uint32 sub_80031FA0(uint32 weapon, uint32 mode, uint32 value);
uint32 sub_8003C538(uint32 object, uint32 value);
uint32 sub_8001D5A0(uint32 object);
uint32 sub_8002CB7C(uint32 weapon);
uint32 sub_80020890(uint32 object, uint32 ticks);
void inverse_transform_host_point(uint32 matrix, const sint32 *source, sint32 *destination);
uint32 sub_80016DFC(uint32 source, uint32 destination);

/* src/batch_3.c */
sint32 sub_80016C54(uint32 matrix);
sint32 sub_80016C88(uint32 matrix);
sint32 v8_native_16C54_host(const MATRIX *matrix);
sint32 v8_native_16C88_host(const MATRIX *matrix);
void sub_80043974(uint32 matrix);

uint32 sub_80043408(uint32 matrix, uint32 vector, uint32 destination);
uint32 sub_8001BE5C(uint32 model, uint32 matrix, uint32 ordering_table);

uint32 sub_800170C8(uint32 low, uint32 high);

uint32 sub_80024D54(uint32 source, uint32 target, uint32 range, uint32 flags);

/* src/batch_3.c */
uint32 sub_80024D30(uint32 source, uint32 target, uint32 range, uint32 flags, uint32 return_address);

uint32 sub_8001FFD4(uint32 list, uint32 kind);
uint32 sub_8001FF58(uint32 list, uint32 kind, uint32 excluded);
uint32 sub_8003D080(uint32 mask, uint32 source, uint32 incoming_v1);
uint32 sub_80023D00(void);
uint32 v8_native_terrain_call3(uint32 callback, uint32 object, uint32 mode, uint32 value);
uint32 sub_80025400(uint32 x, uint32 z);
uint32 sub_8003FAC4(uint32 object, uint32 descriptor, uint32 kind);
uint32 sub_8001D708(uint32 object);
void sub_800205F8(uint32 object);

/* src/batch_4.c */
uint32 sub_8001FD9C(sint32 kind);
uint32 sub_80020000(uint32 list, sint32 kind, uint32 excluded);
uint32 sub_8002111C(uint32 tree, sint32 kind, uint32 excluded);
uint32 sub_80021830(sint32 kind, uint32 excluded);
uint32 sub_8003FBC8(uint32 object);
uint32 sub_8003FC50(uint32 object);
uint32 sub_801000EC(uint32 object, uint32 mode, uint32 value);
uint32 sub_8010059C(uint32 object, uint32 mode, uint32 value);

uint32 sub_8001AB98(uint32 descriptor, uint32 kind);
uint32 sub_8001FE8C(uint32 list, uint32 object);
uint32 sub_8001D624(uint32 object);
uint32 sub_8004410C(void);
void sub_8004483C(uint32 voice, uint32 table, uint32 sample, uint32 position);
uint32 sub_8003FD24(uint32 position, uint32 kind);
uint32 sub_8003FC94(uint32 object);
uint32 sub_800176F8(uint32 object, uint32 velocity, uint32 point);
uint32 sub_8002C958(uint32 object, sint32 damage, uint32 point, uint32 mode);
uint32 sub_80020778(uint32 object);
uint32 sub_8001AC44(uint32 descriptor, uint32 kind, uint32 bytes, uint32 flags);
uint32 sub_8002036C(uint32 object, uint32 incoming_s1);
uint32 sub_800449BC(uint32 position);
uint32 sub_80044574(uint32 voice, uint32 volume, uint32 incoming_v0);
uint32 sub_800441C8(uint32 voice, uint32 incoming_v0);
uint32 sub_800443C8(uint32 voice, uint32 table, uint32 sample, uint32 volume, uint32 incoming_v0);
uint32 sub_80020744(uint32 object);
uint32 sub_8001F9CC(uint32 object, uint32 time);
uint32 sub_800447E8(uint32 voice, uint32 table, uint32 sample, uint32 position);

/* src/batch_5.c */
uint32 sub_8001AC08(uint32 object);
uint32 sub_8001FD08(uint32 x, uint32 z);
uint32 sub_80020844(uint32 object);
uint32 sub_80100228(uint32 module, uint32 object, uint32 mode, uint32 value);
uint32 sub_8010068C(uint32 module, uint32 object, uint32 mode, uint32 value);
uint32 sub_80100C18(uint32 object, uint32 mode);
uint32 sub_801014D0(uint32 module, uint32 object, uint32 mode, uint32 value);

uint32 sub_8004366C(uint32 matrix);
uint32 sub_80043358(uint32 matrix, uint32 vector, uint32 destination);
void v8_native_43358(uint32 matrix, const sint32 *source, sint32 *destination);
uint32 sub_800435C0(uint32 matrix, uint32 input, uint32 output);
uint32 sub_8001787C(uint32 object, uint32 bounds);
uint32 sub_80017160(void);
uint32 sub_8001F5A0(uint32 object, uint32 collision);
uint32 sub_8001D68C(uint32 destination, uint32 object, uint32 descriptor);
uint32 sub_8002C6FC(uint32 object, sint32 damage, uint32 point, uint32 mode);
uint32 sub_8001BDA0(uint32 object, uint32 index, uint32 incoming_s1);
uint32 sub_8003E254(uint32 model, sint32 x, sint32 z);

/* src/batch_6.c */
uint32 sub_800434F8(uint32 matrix, uint32 vector, uint32 destination);
uint32 v8_native_434F8(uint32 matrix, sint16 *vector);
uint32 v8_native_176F8(uint32 object, const sint32 *velocity, uint32 point);
uint32 sub_8003E564(uint32 object, uint32 model);
uint32 sub_80040234(uint32 point);
uint32 sub_80100C70(uint32 module, uint32 object, uint32 mode, uint32 value);

uint32 sub_80021A30(uint32 tree, sint32 minimum, sint32 maximum, const sint32 *bounds);
uint32 sub_80017324(uint32 object);
uint32 sub_800207C4(uint32 object);
uint32 sub_80031294(uint32 object);
uint32 sub_8003FEA8(uint32 position, uint32 color);

/* src/batch_7.c */
uint32 sub_800207F8(uint32 object);
uint32 sub_8010007C(uint32 module, uint32 object, uint32 mode, uint32 value);
uint32 sub_80100BE8(uint32 object, uint32 mode, uint32 value);
uint32 sub_80100C50(uint32 object, uint32 mode);
uint32 sub_80100CBC(uint32 module, uint32 object, uint32 mode, uint32 value);
uint32 sub_80101274(uint32 image, uint32 object, uint32 mode);

sint32 sub_8001D748(uint32 object, const sint32 *point, sint16 *normal, uint32 *surface_out);
uint64 sub_800171D4(uint32 first_vector, uint32 second_vector);
uint32 sub_800172B4(uint32 destination, uint32 source, uint32 angular);
void sub_8003E76C(uint32 object, uint32 incoming_s1);
uint32 sub_8001DC1C(uint32 object);
uint32 sub_800202F4(uint32 object);
uint32 sub_8001FE50(uint32 list, uint32 object);
uint32 normalize_guest_matrix(uint32 matrix, uint32 destination);
uint32 sub_8001B0C4(uint32 object);
uint32 sub_8001D470(uint32 bytes);

/* src/batch_8.c */
uint32 sub_80100244(uint32 module, uint32 object, uint32 mode, uint32 value);
uint32 sub_80100940(uint32 module, uint32 object, uint32 mode, uint32 value);

uint32 sub_8001BDDC(uint32 object, uint32 incoming_v0);
uint32 sub_8001ADD0(uint32 object, uint32 asset, uint32 kind, uint32 flags);
uint32 sub_800223DC(uint32 object, uint32 mode, uint32 value);
uint32 sub_8001D4F0(uint32 parent, uint32 child);
void sub_80044484(uint32 voice, uint32 table, uint32 sample, uint32 volume);

/* src/batch_9.c */
uint32 sub_80100168(uint32 object, uint32 mode);
uint32 sub_8010020C(uint32 object, uint32 mode, uint32 value);
uint32 sub_801002BC(uint32 module, uint32 object, uint32 mode, uint32 value);
uint32 sub_801004E8(uint32 module, uint32 object, uint32 mode, uint32 value);
void sub_80044AC8(uint32 table, uint32 sample, uint32 point);

uint32 sub_8001B038(uint32 object, uint32 kind);
uint32 sub_8001B2FC(uint32 parent, uint32 descriptor, uint32 child);

/* src/batch_10.c */
uint32 sub_801006D4(uint32 object, uint32 mode);
uint32 sub_80100A9C(uint32 object, uint32 mode);
uint32 sub_80100BD0(uint32 module, uint32 parent, uint16 kind);
uint32 sub_8003D898(uint32 camera);
uint32 sub_8003D8C4(uint32 camera);
uint32 sub_8003D918(uint32 owner, uint32 mode);
uint32 sub_8003DA98(uint32 camera);

void sub_80045088(uint32 allocation);
uint32 sub_80042E78(uint32 state, uint32 path);
uint32 sub_80042F98(uint32 object, uint32 state, uint32 distance);

/* src/batch_11.c */
void sub_80042F5C(uint32 state);
uint32 sub_80100C88(uint32 module, uint32 object, uint32 mode, uint32 value);

uint32 sub_80016DA8(uint32 destination);
uint32 sub_8001FF0C(uint32 list, uint32 object);
uint32 sub_800446DC(uint32 position);
uint32 sub_80015368(uint32 text);

/* src/batch_12.c */
uint32 sub_80101A90(uint32 image, uint32 object, uint32 mode);
uint32 sub_80101BB8(uint32 image, uint32 module, uint32 point, uint32 asset, uint16 kind, uint16 child_kind, uint16 interval, uint32 lifetime);
uint32 sub_80101CA8(uint32 image, uint32 object, uint32 mode);
uint32 sub_80022C78(uint32 node);
uint32 sub_80101D00(uint32 module, uint32 object, uint32 mode, uint32 value);
uint32 sub_80101FE0(uint32 module, uint32 object, uint32 mode, uint32 value);

uint32 sub_8001178C(uint32 count, uint32 bytes);

/* src/batch_13.c */
uint32 sub_800188EC(uint32 texture, uint32 rectangle, uint32 palette);
uint32 v8_native_188EC(uint32 texture, sint16 *rectangle, sint16 *palette);
uint32 sub_80100190(sint32 index);
uint32 sub_801003C4(uint32 object, uint32 mode, uint32 value);

MATRIX *v8_native_1D68C(MATRIX *destination, uint32 object, uint32 descriptor);
uint32 sub_8002BC18(uint32 object);

/* src/batch_14.c */
uint32 sub_80021888(sint32 kind);
uint32 sub_801006CC(uint32 object, uint32 mode, uint32 value);

/* src/batch_15.c */
uint32 sub_8001D5E0(uint32 object);
uint32 sub_80100C30(uint32 module, uint32 object, uint32 mode, uint32 value);

uint32 v8_native_205F8(uint32 object);

/* src/batch_16.c */
uint32 sub_80101118(uint32 object, uint32 mode, uint32 value);
uint32 sub_801011B0(uint32 object, uint32 mode, uint32 value);
uint32 sub_8010135C(uint32 object, uint32 mode, uint32 value);
uint32 sub_801013E0(uint32 object, uint32 mode, uint32 value);
uint32 sub_80101464(uint32 module, uint32 object, uint32 mode, uint32 value);
uint32 sub_80101580(uint32 module, uint32 object, uint32 mode);
uint32 sub_80101734(uint32 module, uint32 object, uint32 mode, uint32 value);
uint32 sub_80101A98(uint32 object, uint32 mode, uint32 value);

/* src/batch_17.c */
sint32 sub_80016810(uint32 left, uint32 right);
sint32 v8_native_16810(const sint16 *left, const sint16 *right);
uint32 sub_80043224(uint32 source, uint32 destination);
sint32 *v8_native_43224(uint32 source, sint32 *destination);
uint32 v8_native_16A20(const sint32 *vector);
uint32 sub_80100FA8(uint32 light, const sint32 *point, const sint16 *normal);
uint32 sub_801011A0(uint32 module, uint32 output, uint32 color, uint32 point, uint32 normal);
uint32 sub_8010243C(uint32 count);

/* src/batch_18.c */
uint32 sub_80106184(uint32 first_low, sint32 first_high, uint32 second_low, sint32 second_high);

/* src/batch_19.c */
uint32 sub_801060AC(uint32 stream, uint32 rectangle, uint32 flags);
uint32 sub_801060D0(uint32 module, uint32 stream, uint32 flags);
uint32 sub_801060F8(uint32 image, uint32 x, uint32 y, uint32 flags);
uint32 sub_8010613C(uint32 image, uint32 x, uint32 y, uint32 clip, uint32 flags);
uint32 sub_801061C4(uint32 packet, uint32 next);
uint32 sub_801061F4(uint32 packet);
uint32 sub_80106214(uint32 packet);
uint32 sub_8010638C(uint32 stream);

/* src/batch_20.c */
uint32 sub_80106234(sint32 mode);
uint32 sub_80106414(uint32 output, uint32 words);
uint32 sub_80106434(sint32 mode);
uint32 sub_80106470(sint32 mode);
PsxInterruptCallback sub_801064AC(PsxInterruptCallback callback);
PsxInterruptCallback sub_801064D0(PsxInterruptCallback callback);
uint32 sub_801064F4(sint32 mode);
uint32 sub_80106828(void);
uint32 sub_80106840(uint32 label);
uint32 sub_801068C4(sint32 size);
uint32 sub_801068F4(uint32 source, uint32 destination, uint32 table);

/* src/batch_21.c */
uint32 sub_800402B8(uint32 pool, uint32 descriptor, uint16 kind, uint32 bytes, sint32 count, uint32 incoming_v1);
uint32 sub_80040378(uint32 pool);
uint32 sub_801000E4(uint32 module, uint32 object, uint32 mode, uint32 value);
uint32 sub_801001CC(uint32 object, uint32 mode, uint32 value);
uint32 sub_801002B0(uint32 module, uint32 object, uint32 mode, uint32 value);
uint32 sub_8010047C(uint32 module, uint32 parent);

/* src/batch_22.c */
uint32 sub_80100540(uint32 module, uint32 object, uint32 mode, uint32 value);
uint32 sub_80100668(uint32 module, uint32 object, uint32 mode, uint32 value);
uint32 sub_80100870(uint32 module, uint32 object, uint32 mode, uint32 value);
uint32 sub_80100A30(uint32 object, uint32 mode, uint32 value);
uint32 sub_80100E78(uint32 module, uint32 object, uint32 mode, uint32 value);
uint32 sub_80101028(uint32 object, uint32 mode, uint32 value);

/* src/batch_23.c */
uint32 sub_80029C64(uint32 x, uint32 z);
uint32 sub_80029DA4(uint32 x, uint32 z);
uint32 sub_801000F4(uint32 module, uint32 object, uint32 mode, uint32 value);
uint32 sub_80100854(uint32 module, uint32 object, uint32 mode, uint32 value);
uint32 sub_80100B34(uint32 module, uint32 object, uint32 mode, uint32 value);
uint32 sub_80100C6C(uint32 object, uint32 mode);
uint32 sub_80100E54(uint32 module, uint32 object, uint32 mode, uint32 value);
uint32 sub_801010C4(uint32 object, uint32 mode, uint32 value);

/* src/batch_24.c */
uint32 sub_80012050(uint32 index, uint8 frames);
uint32 sub_8002123C(uint32 tree, uint32 callback, uint32 value);
uint32 sub_801001AC(uint32 node, uint32 value);
uint32 sub_80100200(uint32 module, uint32 object, uint32 mode, uint32 value);
uint32 sub_801003F4(uint32 object, uint32 sample);
uint32 sub_801004A8(uint32 module, uint32 object, uint32 mode, uint32 value);
uint32 sub_80100624(uint32 object, uint32 flags);
uint32 sub_801006F4(uint32 object, uint32 mode, uint32 value);
uint32 sub_8010076C(uint32 module, uint32 object, uint32 mode, uint32 value);

/* src/batch_25.c */
uint32 sub_80100970(uint32 module, uint32 object, uint32 mode, uint32 value);
uint32 sub_80100CA0(uint32 object, uint32 mode, uint32 value);
uint32 sub_8010100C(uint32 object, uint32 mode);

/* src/batch_26.c */
uint32 sub_8003FDCC(uint32 position, uint16 kind, sint32 duration);
uint32 v8_native_3FDCC(const sint32 *position, uint16 kind, sint32 duration);
uint32 sub_8001ABD0(uint32 object);
uint32 sub_80021808(sint32 kind);
uint32 sub_801010F4(uint32 module, uint32 object, uint32 mode, uint32 value);
uint32 sub_8010183C(uint32 module, uint32 object, uint32 target);
uint32 sub_80101904(uint32 module, uint32 object, uint32 mode, uint32 value);
uint32 sub_80101ACC(uint32 object, uint32 mode, uint32 value);

/* src/batch_27.c */
uint32 sub_8002185C(uint32 event, uint32 value);
uint32 sub_8001F974(uint32 object, uint32 contact, uint32 destination);
uint32 sub_801025EC(uint32 object, uint32 mode, uint32 value);

/* src/batch_28.c */
uint32 sub_8010266C(uint32 module, uint32 object, uint32 mode, uint32 value);

/* src/batch_29.c */
uint32 sub_80101C58(uint32 module, uint32 object, uint32 mode, uint32 value);

/* src/batch_30.c */
uint32 sub_801002C4(uint32 object, uint32 mode);
uint32 sub_8010031C(uint32 module, uint32 object, uint32 mode, uint32 value);
    #ifndef V8_LOAD_MODULE
uint32 sub_801005E8(uint32 object, uint32 mode, uint32 value);
    #endif
uint32 sub_80100964(uint32 module, uint32 object, uint32 mode, uint32 value);
uint32 sub_80100C1C(uint32 module, uint32 object, uint32 mode, uint32 value);
uint32 sub_80100E70(uint32 object, uint32 mode);
uint32 sub_80100EB4(uint32 module, uint32 object, uint32 mode, uint32 value);
uint32 sub_80101220(uint32 module, uint32 object, uint32 mode, uint32 value);

/* src/batch_31.c */
uint32 sub_80100234(uint32 module, uint32 object, uint32 mode, uint32 value);
uint32 sub_8010035C(uint32 object, uint32 mode, uint32 value);
uint32 sub_801003EC(uint32 object, uint32 mode, uint32 value);
uint32 sub_801004CC(uint32 object, uint32 mode, uint32 value);
uint32 sub_801005E4(uint32 object, uint32 mode, uint32 value);
uint32 sub_80100688(uint32 object);
uint32 sub_8010072C(uint32 object);
uint32 sub_80100950(uint32 object, uint32 mode);
uint32 sub_80100FA4(uint32 module, uint32 object, uint32 mode, uint32 value);
uint32 sub_801010A8(uint32 module, uint32 object, uint32 mode, uint32 value);

/* src/batch_32.c */
uint32 sub_801009A8(uint32 module, uint32 object, uint32 mode, uint32 value);
uint32 sub_8010129C(uint32 module, uint32 object, uint32 mode, uint32 value);

/* src/batch_33.c */
uint32 sub_80043248(uint32 source, uint32 destination);
uint32 v8_native_43248(const sint32 *source, uint32 destination);
uint32 sub_8010178C(uint32 module, uint32 object, uint32 mode, uint32 value);

/* src/batch_34.c */
uint32 sub_80101050(uint32 object, uint32 mode);
uint32 sub_80101A94(uint32 module, uint32 object, uint32 mode, uint32 value);

/* src/batch_35.c */
uint32 sub_8010EDB0(uint32 text, sint8 character);
uint32 sub_80101B54(uint32 rectangle, uint32 text, uint32 font);
uint32 sub_80019138(uint32 object, uint32 text);
uint32 sub_80101E10(uint32 module, uint32 text, uint32 font, uint32 x, uint32 y, uint32 flags, uint32 incoming_s4, uint32 incoming_s7);
uint32 sub_80019034(uint32 asset, uint32 flags);
uint32 sub_800190A8(uint32 object);
uint32 v8_native_1A24C(const PSX_RECT *rectangle);
uint32 sub_8001A2AC(uint32 rectangle, uint32 x, uint32 y);
uint32 sub_800183EC(uint32 node, uint32 incoming_v0);
uint32 sub_800126F0(void);
uint32 sub_80052544(uint32 address);
void sub_80101D6C(uint32 text, uint32 font, uint32 x, uint32 y);
void sub_80019E20(void);
void v8_native_19A58(uint32 object, uint32 text, const PSX_RECT *rectangle, uint32 flags, uint32 incoming_s2, uint32 incoming_s3);
uint32 sub_800120D4(void);

/* src/game_native_shell_c690.c */
void sub_8010C690(uint32 base);
uint32 sub_801016B4(uint32 record);

/* src/batch_36.c */
uint32 sub_80102174(uint32 module, uint32 text, uint32 flags, uint32 incoming_s4, uint32 incoming_s7);
uint32 sub_801021A0(uint32 module);
uint32 sub_801021D4(uint32 module);

/* src/batch_35.c */
void v8_native_shell_1B54(PSX_RECT *rectangle, uint32 text, uint32 font);

/* src/batch_37.c */
void sub_80019F44(uint32 x0, uint32 y0, uint32 x1, uint32 y1, uint32 color);
void v8_native_19F44(uint32 x0, uint32 y0, uint32 x1, uint32 y1, uint32 color);
void sub_80019F9C(uint32 rectangle, uint32 color);
void v8_native_19F9C(const PSX_RECT *rectangle, uint32 color);
void sub_80101C4C(uint32 rectangle, uint32 text, uint32 font);
void v8_native_shell_1C4C(const PSX_RECT *rectangle, uint32 text, uint32 font);

/* src/batch_39.c */
uint32 sub_8010CFEC(uint32 value);
uint32 sub_8010D004(uint32 value);
uint32 sub_8010DBCC(uint32 stream, uint32 rectangle, uint32 flags);
uint32 sub_8010DEE0(uint32 module, uint32 value);
uint32 sub_8010DEF4(uint32 module, uint32 value);
uint32 sub_8010DF08(uint32 module, uint32 value);

/* src/batch_40.c */
uint32 sub_8001265C(void);
uint32 sub_80012684(uint32 path);
void sub_800126C8(void);
uint32 sub_8010E2A8(uint32 address);

/* src/batch_41.c */
uint32 sub_80012584(void);
uint32 sub_800125FC(void);
uint32 sub_80012600(uint32 incoming_v0);

/* src/batch_42.c */
uint32 sub_8001276C(uint32 display, uint32 draw, uint32 ordering);
uint32 sub_800127F4(void);
uint32 sub_800129AC(const char *text, uint32 player, uint32 x, uint32 y);
uint32 sub_80015164(uint32 high_resolution);
uint32 sub_80015288(uint32 text);

/* src/batch_43.c */
uint32 sub_80043BE4(void);
uint32 sub_80043C0C(void);

/* src/batch_44.c */
uint32 sub_80012A90(uint32 font, uint32 player);
uint32 sub_80043AEC(void);

/* src/batch_45.c */
uint32 sub_800136C4(uint32 text, uint32 record);
uint32 v8_native_136C4_host(uint8 *text, uint32 capacity, uint32 record);
uint32 v8_format_result_buffer(uint8 *text, uint32 capacity, uint32 offset, uint32 format, const uint32 *words, uint32 count);

/* src/batch_46.c */
uint32 sub_80018E28(uint32 source);
uint32 sub_80018EFC(uint32 source);
void sub_80018F3C(uint32 descriptor);

/* src/batch_47.c */
uint32 sub_8001392C(uint32 font);

/* src/batch_48.c */
uint32 sub_800166DC(uint32 list);
uint32 sub_8001670C(uint32 list);
uint32 sub_80016720(void);
uint32 sub_80016750(uint32 node, uint32 inserted);
uint32 sub_8001676C(uint32 node, uint32 inserted);
uint32 sub_80016788(uint32 node);
uint32 sub_800167A4(uint32 node, uint32 inserted);
uint32 sub_800167BC(uint32 node);
uint32 sub_800167D8(uint32 list, uint32 inserted);
uint32 sub_800167F4(uint32 list);

/* src/batch_49.c */
uint32 sub_80016860(uint32 first, uint32 second);
uint32 sub_800168B0(uint32 source, uint32 output);
uint32 sub_80016940(uint32 vector);
uint32 sub_80016960(uint32 vector);
uint32 sub_800169C8(uint32 vector);

/* src/batch_50.c */
uint64 sub_80016C34(uint32 vector);
sint32 sub_80016CB8(uint32 matrix);
sint32 v8_native_16CB8_host(const MATRIX *matrix);
uint32 sub_80016CEC(uint32 source, uint32 output);
uint32 sub_80016FA8(uint32 output, uint32 source);

/* src/game_native_media_ready.c */
uint32 v8_native_data_media_ready(void);
uint32 sub_8001356C(uint32 font);

/* src/batch_51.c */
uint32 sub_80015264(void);
uint32 sub_80015268(uint32 font);

/* src/batch_52.c */
uint32 sub_8001856C(uint32 page);
uint32 sub_8001A604(uint32 descriptor);
uint32 sub_8001D544(uint32 owner, uint32 inserted);
uint32 sub_8001D6E0(uint32 object);
uint32 sub_8001E19C(uint32 object);

/* src/batch_54.c */
uint32 sub_8001A1AC(uint32 image);

/* src/batch_55.c */
uint32 sub_8001D840(uint32 object, uint32 point, uint32 output);

/* src/batch_56.c */
uint32 sub_8001A5B4(uint32 allocation, uint32 incoming_v0);
uint32 sub_8001FFB4(uint32 list, uint32 kind);
uint32 sub_800204A4(uint32 object);
uint32 sub_80040E18(uint32 allocation, uint32 incoming_v0);
uint32 sub_80041DA0(uint32 resource);
uint32 sub_80041E80(void);

/* src/batch_57.c */
uint32 sub_80018FC0(uint32 table);
uint32 sub_80018FC4(uint32 table, uint32 incoming_v0);
uint32 sub_8001A5D4(uint32 link, uint32 descriptor);
uint32 sub_800217E8(uint32 tree, uint32 object);
uint32 sub_80021810(uint32 tree, sint32 kind);

/* src/batch_58.c */
uint32 sub_80021838(uint32 tree, uint32 excluded, sint32 kind_from_v0);
uint32 sub_80021864(uint32 tree, uint32 value, uint32 event_from_v0);
uint32 sub_800218D0(sint32 kind, uint32 excluded);
uint32 sub_8002249C(uint32 cursor);
uint32 sub_800224B4(uint32 cursor);
uint32 sub_800224EC(uint32 cursor);

/* src/batch_59.c */
uint32 sub_80022044(uint32 node, uint32 counts);
uint32 v8_native_200B8_count(uint32 list, uint32 *counts, uint32 incoming_v0);
uint32 sub_800220D4(void);

/* src/batch_60.c */
uint32 sub_80020968(uint32 tree, uint32 incoming_v0);
uint32 sub_800222A8(uint32 object, uint32 mode);
uint32 sub_80022CB0(uint32 object, uint32 mode);
uint32 sub_8002471C(const PSX_RECT *rectangle, uint32 flags, uint32 tree);

/* src/batch_61.c */
uint32 sub_80022A1C(void);

/* src/batch_62.c */
uint32 sub_80029CB4(uint32 x, uint32 z);
uint32 sub_80029CF4(uint32 x, uint32 z);
uint32 sub_80029D3C(uint32 x, uint32 z);
uint32 sub_80029D80(uint32 block, uint32 x, uint32 z);
uint32 sub_8002A478(uint32 object, uint32 mode, uint32 kind);
uint32 sub_8002A49C(uint32 object, uint32 mode, uint32 kind);
uint32 sub_8002A550(uint32 object, uint32 mode, uint32 kind);
uint32 sub_8002A574(uint32 object, uint32 mode, uint32 kind);

/* src/batch_63.c */
uint32 sub_8002ACCC(void);
uint32 sub_8002B8D0(uint32 player);
uint32 sub_8002B940(uint32 object);
uint32 sub_8002BFB8(uint32 object, uint32 mode);

/* src/batch_64.c */
uint32 sub_80040A80(uint32 resource, uint32 kind, uint32 position);
uint32 v8_native_40A80_host(uint32 resource, uint32 kind, const sint32 *position);

/* src/batch_65.c */
uint32 sub_8003F4A0(uint32 resource, uint32 index, uint32 matrix, uint32 mode);
uint32 v8_native_3F4A0_host(uint32 resource, uint32 index, const MATRIX *matrix, uint32 mode);

/* src/batch_66.c */
uint32 sub_80040C40(uint32 resource, uint32 kind, uint32 matrix, uint32 spread, sint32 count);
uint32 v8_native_40C40_host(uint32 resource, uint32 kind, const MATRIX *matrix, uint32 spread, sint32 count);

/* src/batch_67.c */
uint32 sub_80040B38(uint32 object, uint32 mode);

/* src/batch_68.c */
uint32 sub_8003F0B4(uint32 resource, uint32 index, uint32 matrix);

/* src/batch_69.c */
uint32 sub_8003F89C(uint32 object, uint32 resource, uint32 index, uint32 effects);
uint32 sub_8003FA78(uint32 object, uint32 mode);

/* src/batch_70.c */
uint32 sub_8003F45C(uint32 object, uint32 mode);

/* src/batch_72.c */
uint32 sub_8002BDD0(uint32 object, uint32 mode, uint32 value, uint32 incoming_sp);

/* src/batch_73.c */
uint32 sub_80040540(uint32 object, uint32 mode, uint32 update_matrix);

/* src/batch_74.c */
uint32 sub_80040470(uint32 object, uint32 mode);
uint32 sub_800404C4(uint32 object, uint32 mode);
uint32 sub_80040894(uint32 object, uint32 mode);

/* src/batch_75.c */
uint32 sub_8004007C(uint32 object, uint32 mode);
uint32 sub_8004035C(uint32 object);
uint32 sub_800403C0(uint32 object, uint32 mode);

/* src/batch_76.c */
uint32 sub_8003E7B4(uint32 object, uint32 mode, uint32 value);
uint32 sub_8003E868(uint32 object, uint32 mode);
uint32 sub_8003E8A0(uint32 object, uint32 mode, uint32 contact);
uint32 sub_8003EAB0(uint32 object, uint32 mode, uint32 contact);

/* src/batch_77.c */
uint32 sub_8003ED38(uint32 object, uint32 mode);
uint32 sub_8003EFC8(uint32 object, uint32 mode, uint32 contact);

/* src/batch_78.c */
uint32 sub_80041D40(uint32 object_count, uint32 index_count);
uint32 sub_800420F4(uint32 object);
uint32 sub_800422D8(uint32 x, uint32 z, uint32 radius, uint32 incoming_v0);

/* src/batch_81.c */
uint32 sub_8004319C(uint32 matrix, uint32 vector, uint32 destination);
uint32 sub_800436C8(uint32 matrix);
uint32 sub_80043864(uint32 matrix, uint32 scale, uint32 destination);

/* src/batch_82.c */
uint32 sub_80044054(void);
uint32 sub_80044188(void);
uint32 sub_80044594(uint32 voice, uint32 pitch, uint32 incoming_v0);

/* src/batch_83.c */
void sub_80043DF8(uint32 filename, sint32 character);

/* src/batch_84.c */
uint32 sub_800451F8(void);

uint32 sub_8003D988(uint32 object, uint32 x, uint32 y, uint32 z);

/* src/batch_85.c */
uint32 sub_80044B2C(uint32 filename);

/* src/batch_86.c */
uint32 sub_8003B138(uint32 object, uint32 mode, uint32 contact);
uint32 sub_8003BDE0(uint32 object, uint32 mode);
uint32 sub_8003DA68(uint32 object, uint32 position);

/* src/batch_88.c */
uint32 sub_8001B448(uint32 asset, uint32 index);
uint32 sub_80020210(uint32 list, uint32 required, uint32 excluded, uint32 position);
uint32 sub_8002A1E8(uint32 screen, uint32 ordering, uint32 packet, uint32 polygon, uint32 incoming_t1, uint32 *native_ordering);

/* src/batch_89.c */
uint32 sub_80020AD0(uint32 list);
uint32 sub_80020BEC(uint32 tree, uint32 bounds);
uint32 sub_80020D3C(void);

/* src/batch_93.c */
uint32 sub_8002C210(uint32 object, uint32 mode);

/* src/batch_94.c */
uint32 sub_8002B98C(uint32 object, uint32 mode, uint32 value, uint32 incoming_sp);

/* src/batch_95.c */
uint32 sub_8002B610(uint32 position, uint32 radius, uint32 model, uint32 matrix, uint32 scale, uint32 ordering);
uint32 v8_native_2B610_host(uint32 position, uint32 radius, uint32 model, uint32 matrix, sint32 scale, uint32 *ordering);

/* src/batch_96.c */
uint32 sub_8002C99C(uint32 object, uint32 slot);
uint32 sub_8002CA94(uint32 object, uint32 slot);

/* src/batch_97.c */
uint32 sub_8001EF74(uint32 shape, uint32 matrix, uint32 height, uint32 point, uint32 normal);
uint32 sub_8001F3AC(uint32 object, uint32 matrix, uint32 height, uint32 point, uint32 normal);
uint32 v8_native_1EF74(uint32 shape, uint32 matrix, const uint8 *host_matrix, uint32 height, const sint32 *point, sint16 *normal);
uint32 v8_native_1F3AC(uint32 object, uint32 matrix, const uint8 *host_matrix, uint32 height, const sint32 *point, sint16 *normal);

/* src/batch_98.c */
uint32 sub_80033C74(uint32 object, uint32 mode);
uint32 sub_80033DB4(uint32 x, uint32 z, uint32 radius, sint32 intensity);

/* src/batch_99.c */
uint32 sub_80034E70(uint32 object, uint32 mode);
uint32 sub_80034EF8(uint32 object, uint32 mode);

/* src/batch_100.c */
uint32 sub_80031AFC(uint32 object, uint32 mode);
uint32 sub_800372B0(uint32 object, uint32 mode);
uint32 sub_8003828C(uint32 object, uint32 mode);
uint32 sub_80038CF8(uint32 object, uint32 mode);
uint32 sub_80039274(uint32 object, uint32 mode);
uint32 sub_8003935C(uint32 object, uint32 mode, uint32 contact);

/* src/batch_101.c */
uint32 sub_80029E48(uint32 effect, uint32 ordering);
uint32 v8_native_29E48_host(uint32 effect, uint32 *ordering);
uint32 sub_8002A25C(uint32 x, uint32 y, uint32 ordering);
uint32 v8_native_2A25C_host(uint32 x, uint32 y, uint32 *ordering);

/* src/batch_102.c */
uint32 sub_80030A88(uint32 object, uint32 input);
uint32 sub_80030F34(uint32 object, uint32 mode, uint32 update, uint32 incoming_s1);

/* src/batch_103.c */
uint32 sub_80020620(uint32 object, uint32 value);
uint32 sub_80031454(uint32 object, uint32 contact, uint32 effect_kind, uint32 sound);
uint32 sub_80031BBC(uint32 object, uint32 mode, uint32 contact);

/* src/batch_104.c */
uint32 sub_800321C0(uint32 object, uint32 mode, uint32 value);
uint32 sub_8003277C(uint32 object, uint32 mode, uint32 contact);

/* src/batch_105.c */
uint32 sub_80032AA4(uint32 object, uint32 mode, uint32 contact);
uint32 sub_80032C60(uint32 object, uint32 mode);
uint32 sub_80032E48(uint32 weapon, uint32 owner, sint16 kind);

/* src/batch_106.c */
uint32 sub_80033290(uint32 object, uint32 mode, uint32 contact);
uint32 sub_8003351C(uint32 weapon, uint32 owner, sint16 kind, uint16 parameter);

/* src/batch_107.c */
uint32 sub_8003403C(uint32 object, uint32 mode, uint32 contact);
uint32 sub_800346CC(uint32 weapon, uint32 owner, sint16 kind, uint16 trail_kind, uint16 blast_strength);

/* src/batch_108.c */
uint32 sub_80034B5C(uint32 object);
uint32 sub_80034CEC(uint32 object, uint32 mode, uint32 contact);

/* src/batch_109.c */
uint32 sub_8003502C(uint32 object, uint32 mode, uint32 contact);
uint32 sub_800352AC(uint32 object, uint32 mode, uint32 contact);
uint32 sub_800354E0(uint32 weapon, uint32 owner, sint16 kind, uint32 callback);

/* src/batch_110.c */
uint32 sub_800359C0(uint32 object, uint32 mode, uint32 contact);
uint32 sub_80035CF8(uint32 weapon, uint32 mode, uint32 owner);

/* src/batch_111.c */
uint32 sub_8003607C(uint32 weapon, uint32 mode, uint32 owner);
uint32 sub_800363E0(uint32 object, uint32 mode, uint32 update_enabled);
uint32 sub_80036910(uint32 weapon, uint32 mode, uint32 owner);

/* src/batch_112.c */
uint32 sub_80036AD8(uint32 object, uint32 mode, uint32 contact);
uint32 sub_80036D48(uint32 weapon, uint32 mode, uint32 owner);

/* src/batch_113.c */
uint32 sub_8003733C(uint32 object, uint32 mode, uint32 value, uint32 incoming_s1);
uint32 v8_native_homing_particle_callback(uint32 object, uint32 mode, uint32 value);

/* src/batch_114.c */
uint32 sub_800378D0(uint32 weapon, uint32 mode, uint32 owner);
uint32 sub_80037B94(uint32 object, uint32 mode, uint32 value);

/* src/batch_115.c */
uint32 sub_80037D34(uint32 weapon, uint32 mode, uint32 owner);
uint32 sub_800380C8(uint32 object, uint32 mode);

/* src/batch_116.c */
uint32 sub_80038324(uint32 object, uint32 mode, uint32 contact);
uint32 sub_8003846C(uint32 object, uint32 mode);
uint32 sub_8003880C(uint32 weapon, uint32 mode, uint32 owner);
uint32 sub_80038A0C(uint32 object, uint32 mode, uint32 contact);
uint32 sub_8001FCB4(uint32 object, uint32 time);

/* src/batch_117.c */
uint32 sub_80038D18(uint32 object, uint32 mode, uint32 refresh);
uint32 sub_80038FC0(uint32 weapon, uint32 mode, uint32 owner);

/* src/batch_118.c */
uint32 sub_80039458(uint32 object, uint32 mode, uint32 contact);
uint32 sub_8003959C(uint32 object, uint32 mode, uint32 value);

/* src/batch_119.c */
uint32 sub_80039D14(uint32 weapon, uint32 mode, uint32 value);
uint32 sub_8003A084(uint32 object, uint32 mode, uint32 value, uint32 incoming_s2);

/* src/batch_120.c */
uint32 sub_8003A56C(uint32 weapon, uint32 mode, uint32 value);
uint32 sub_8003A9DC(uint32 object, uint32 mode, uint32 contact);

/* src/batch_121.c */
uint32 sub_8003AB64(uint32 weapon, uint32 mode, uint32 owner);

/* src/batch_122.c */
uint32 sub_8003B1E0(uint32 object, uint32 mode, uint32 refresh);
uint32 sub_8003B3C8(uint32 weapon, uint32 mode, uint32 owner);

/* src/batch_123.c */
uint32 sub_8003B8D4(uint32 object, uint32 mode, uint32 value);
uint32 sub_8003BEA8(uint32 weapon, uint32 mode, uint32 owner);

/* src/batch_124.c */
uint32 sub_8003CB64(uint32 object, uint32 mode, uint32 contact);
uint32 sub_80021B80(uint32 callback, uint32 asset, uint32 kind, uint32 flags);
uint32 sub_8001B0C4(uint32 object);

/* src/batch_126.c */
uint32 sub_80015B9C(void);
uint32 sub_80015BA0(void);

/* src/batch_127.c */
uint32 sub_8001E164(uint32 object, uint32 mode, uint32 value);

/* src/batch_128.c */
uint64 sub_8010DCA4(uint64 dividend, uint64 divisor);
uint64 sub_8010DCC4(uint64 dividend, uint64 divisor);

/* src/batch_129.c */
uint32 sub_8010E330(uint32 output, uint32 words);
uint32 sub_8010E350(uint32 mode);
uint32 sub_8010E38C(uint32 mode);
uint32 sub_8010E744(void);

/* src/batch_130.c */
PsxInterruptCallback sub_8010DF1C(PsxInterruptCallback callback);
uint32 sub_8010E150(sint32 mode);
PsxInterruptCallback sub_8010E3C8(PsxInterruptCallback callback);
PsxInterruptCallback sub_8010E3EC(PsxInterruptCallback callback);
uint32 sub_8010E410(sint32 mode);
uint32 sub_8010E75C(uint32 label);

/* src/batch_131.c */
uint32 sub_8010E7E0(sint32 size);
uint32 sub_8010E810(uint32 source, uint32 destination, uint32 table);

/* src/batch_132.c */
void sub_80111720(uint32 value);
uint32 sub_801119DC(void);

/* src/batch_133.c */
uint32 sub_80045EC8(uint32 index, uint32 mode);
uint32 sub_8004F1D4(uint32 value);
uint32 sub_8004F478(void);
uint32 sub_800543AC(void);

/* src/batch_134.c */
uint32 sub_800481B8(void);
uint32 sub_80050404(uint32 packet, uint32 inhibit, uint32 enabled);
uint32 sub_8005042C(uint32 packet, uint32 enabled);

/* src/batch_135.c */
uint32 sub_80048148(void);
uint32 sub_80048150(uint32 table);
uint32 sub_80048178(void);
uint32 sub_80048180(uint32 table);

/* src/batch_136.c */
uint32 sub_80015040(PsxInterruptCallback callback);
uint32 sub_800502DC(void);
uint32 sub_800502E4(uint32 table);

/* src/batch_137.c */
void sub_80111A60(void);
void sub_80111A74(void);

/* src/batch_138.c */
uint32 sub_8011185C(void);
uint32 sub_8011188C(void);
uint32 sub_8011193C(void);

/* src/batch_139.c */
uint32 sub_801118C4(void);

/* src/batch_140.c */
uint32 sub_8001CDE0(uint32 handler, uint32 vertex_base, uint32 normal_base, uint32 primitive, uint32 packet, uint32 color, uint32 normal_offset, uint32 ordering_base, uint32 ordering_shift, uint32 *host_ordering);

/* src/batch_141.c */
uint32 sub_80015348(uint32 incoming_sp, uint32 incoming_ra);
uint32 sub_80015338(uint32 argument0, uint32 argument1, uint32 argument2, uint32 argument3, uint32 incoming_sp, uint32 incoming_ra);
void sub_80015390(uint32 cause, uint32 exception_pc, uint32 bad_address);

/* src/batch_142.c */
uint32 sub_800476C4(uint32 descriptor, uint32 buffer, uint32 length);
uint32 sub_80047784(uint32 command, uint32 descriptor, uint32 length, uint32 buffer);

/* src/batch_143.c */
void sub_80111A88(uint32 incoming_ra);
void sub_80111B00(uint32 incoming_ra);
uint32 sub_8011173C(uint32 type, uint32 destination, uint32 argument2, uint32 argument3);
uint32 sub_801117CC(uint32 buffer0, uint32 size0, uint32 buffer1, uint32 size1);

/* src/batch_144.c */
uint32 sub_80047694(uint32 descriptor);

/* src/batch_145.c */
uint32 sub_80044D94(uint32 destination, uint32 source, uint32 count);
uint32 sub_80044D9C(uint32 destination, uint32 source, uint32 count);

/* src/batch_146.c */
uint32 sub_80048118(void);

/* src/batch_147.c */
void sub_8004C65C(void);
uint32 sub_8005398C(void);

/* src/batch_148.c */
typedef void (*V8_EXCEPTION_CONTINUATION)(uint32 pc, uint32 restored_at, void *context);
uint32 sub_8004EF34(uint32 *pixels, sint32 depth, sint32 abr, sint32 x, sint32 y, sint32 width, sint32 height);
void sub_80045240(uint32 cause, uint32 incoming_at, uint32 exception_pc, uint32 bad_address, V8_EXCEPTION_CONTINUATION continue_execution, void *context);

/* legacy canonical definitions */
sint32 sub_800116B4(void);
void sub_800116EC(void);
uint32 sub_80011834(void);
uint32 sub_800118B4(uint32 payload);
uint32 sub_80011914(uint32 index);
uint32 sub_800119C0(uint32 index);
uint32 sub_80011A10(void);
uint32 sub_80011A38(uint32 table, const char *name);
uint32 sub_80011AA8(uint32 slot, const char *name);
uint32 sub_80011ADC(uint32 path);
uint32 sub_80011CCC(void);
uint32 sub_80011F0C(void);
uint32 sub_80011F8C(uint32 lane);
uint32 sub_80012028(uint32 lane, uint32 period, uint32 strength, uint32 secondary, uint32 duration);
uint32 sub_80012088(uint32 buttons, uint32 map_low, uint32 map_high);
uint32 sub_800128D4(void);
void sub_80012980(void);
uint32 sub_80013CAC(void);
uint32 sub_80015010(void);
sint32 sub_80015098(void);
uint32 sub_800159B4(uint32 path);
uint32 sub_80015A00(void);
uint32 sub_80015A20(uint32 destination, uint32 bytes);
uint32 sub_80015BF0(uint32 position, uint32 relative);
uint32 sub_80015E8C(void);
uint32 sub_80015F80(uint32 path);
uint32 sub_80015FB4(void);
uint32 sub_80016024(uint32 mode);
uint32 sub_80016364(void);
sint32 v8_native_dispatch_bios_callback(uint32 address);
void sub_800165CC(uint32 wait);
uint32 sub_80016678(uint32 mode);
uint32 sub_80016E64(uint32 matrix);
uint32 sub_800173FC(uint32 object, uint32 delta, uint32 spin);
void sub_80017D5C(void);
uint32 sub_80017DB4(uint32 node);
void sub_80017E0C(void);
uint32 sub_80017E3C(uint32 parent, uint32 type, uint32 x, uint32 y, uint32 width, uint32 height);
uint32 sub_80017EC4(uint32 node, uint32 split);
uint32 sub_80017F4C(uint32 node, uint32 split);
uint32 sub_80018080(uint32 optional_split);
uint32 sub_80018124(uint32 width, uint32 height, uint32 width_alignment, uint32 height_alignment, uint32 max_width, uint32 max_height);
uint32 sub_80018470(uint32 x, uint32 y);
uint32 sub_8001859C(uint32 clut);
uint32 sub_80018618(uint32 image, uint32 tpage_out, uint32 clut_out, uint32 uv_out, uint32 incoming_s1);
uint32 sub_800187E4(uint32 image, uint32 output, uint32 incoming_s1);
void load_texture_descriptor(uint32 image, uint8 *output, const uint32 *no_clut_context);
uint32 build_textured_sprite(uint8 *packet, uint32 image, uint8 *output, uint32 x, uint32 y);
uint32 sub_80018C3C(uint32 packet, uint32 texture);
uint32 sub_80018D00(uint32 packet, uint32 image, uint32 output, uint32 x, uint32 y);
uint32 sub_80019370(uint32 object, uint32 packet, uint32 character, uint32 x, uint32 y);
void sub_80019E7C(uint32 flags);
void sub_8001A11C(uint32 rectangle, uint32 color);
uint32 sub_8001A1E8(uint32 x, uint32 y, uint32 width, uint32 height);
uint32 sub_8001A24C(uint32 rectangle);
uint32 sub_8001A2CC(uint32 rectangle, uint32 first, uint32 second, uint32 color);
uint32 sub_8001A4AC(uint32 object, uint32 incoming_v0);
uint32 sub_8001A4F8(uint32 object, uint32 alternate);
uint32 sub_8001A584(uint32 object);
uint32 sub_8001A640(uint32 asset, uint32 opaque);
uint32 sub_8001A8FC(uint32 asset);
uint32 sub_8001A91C(uint32 object);
uint32 sub_8001A994(uint32 object);
uint32 sub_8001AA0C(uint32 object);
uint32 sub_8001AFA0(uint32 table, uint32 index, uint32 kind);
uint32 sub_8001AFFC(uint32 object, uint32 index, uint32 kind);
uint32 sub_8001B1F8(uint32 object);
uint32 sub_8001B36C(uint32 object, uint32 index, uint32 incoming_s1);
uint32 sub_8001B3D4(uint32 object, uint32 index, uint32 incoming_s1);
uint32 sub_8001D370(void);
uint32 sub_8001D3D8(void);
uint32 sub_8001D490(uint32 object);
uint32 sub_8001D898(uint32 matrix);
void sub_8001D994(uint32 first, uint32 second, uint32 x, uint32 y);
uint32 sub_8001D9C0(uint32 source, uint32 projection);
uint32 sub_8001DB24(uint32 object, sint32 height);
void sub_8001DCC8(uint32 object, uint32 parent_matrix);
uint32 sub_8001DE08(uint32 object);
uint32 sub_8001E120(uint32 object, uint32 mode, uint32 contact, uint32 return_pc, uint32 caller_sp);
uint32 sub_8001EDB4(uint32 first, uint32 second, uint32 caller_sp);
uint32 sub_8001F51C(uint32 object, uint32 height, const sint32 *point, sint16 *normal);
uint32 sub_8001FC38(uint32 object, uint32 tick);
uint32 sub_80020120(uint32 list, uint32 mask);
uint32 sub_80020190(uint32 list, uint32 mask, uint32 index);
void sub_800205A0(uint32 node);
void sub_800206F0(uint32 list);
void sub_800209CC(uint32 node, sint32 min_x, sint32 max_x, sint32 min_z, sint32 max_z);
uint32 sub_80020F14(uint32 tree, uint32 object, uint32 caller_sp);
uint32 sub_800212C4(uint32 time);
void sub_8002131C(uint32 ticks);
uint32 sub_80021394(uint32 time);
void sub_80021460(void);
void sub_800215D0(void);
void sub_80021600(void);
void sub_80021678(void);
void sub_8002169C(void);
uint32 sub_8002179C(uint32 object);
uint32 sub_80021C20(uint32 index);
uint32 sub_80022524(uint32 *header, uint32 *remaining);
uint32 sub_800225D4(uint32 *header, uint32 *remaining);
uint32 sub_8002263C(uint32 bytes, uint32 prepare);
uint32 sub_80022C54(uint32 object);
void sub_80022CD0(uint32 object, uint32 light, uint32 ordering);
uint32 sub_80022D54(uint32 object);
uint32 sub_80022E38(uint32 object);
uint32 sub_80022E90(uint32 object);
uint32 sub_8002305C(uint32 object);
uint32 sub_80023394(uint32 list, uint32 mask, uint32 position);
uint32 sub_8002346C(uint32 object);
uint32 sub_80023940(uint32 object);
uint32 sub_800239C0(uint32 mask);
uint32 sub_80023A60(void);
uint32 sub_800244C4(uint32 x, uint32 z);
uint32 sub_80024748(uint32 head, uint32 node);
void sub_8002479C(uint32 head);
uint32 sub_800247DC(uint32 x, uint32 z);
uint32 sub_80024888(uint32 origin, uint32 x, uint32 z);
uint32 sub_80024998(uint32 origin);
uint32 sub_80024CC0(uint32 node, sint16 target_x, sint16 target_z);
uint32 sub_800251FC(uint32 mode);
sint16 *sub_80025648(uint32 x, uint32 z, sint16 *output);
void sub_8002623C(uint32 detail, sint32 x, sint32 z, uint32 flags);
void sub_800288FC(uint32 detail, sint32 start, sint32 end, sint32 row, uint32 flags);
void sub_800289D8(uint32 detail, const sint16 *bounds);
void sub_800290B4(void);
void sub_800290D8(void);
void sub_80029750(void);
uint32 sub_8002A3E8(uint32 source, uint32 output, uint32 index);
uint32 sub_8002A40C(uint32 object, uint32 mode, uint32 kind);
uint32 sub_8002A430(uint32 source, uint32 output, uint32 index);
uint32 sub_8002A454(uint32 object, uint32 mode, uint32 kind);
uint32 sub_8002A4C0(uint32 object, uint32 mode, uint32 kind);
uint32 sub_8002A4E4(uint32 source, uint32 output, uint32 index);
uint32 sub_8002A508(uint32 object, uint32 mode, uint32 kind);
uint32 sub_8002A52C(uint32 object, uint32 mode, uint32 kind);
uint32 sub_8002CBE8(uint32 object, uint32 weapon);
void sub_8002CE68(uint32 object, uint32 firing);
uint32 sub_8002CF90(uint32 object, uint32 direction);
uint32 sub_8002D054(uint32 object, uint32 incoming_s1);
uint32 sub_8002E2BC(uint32 object, uint32 reason, uint32 update);
uint32 sub_8002E630(uint32 asset, uint32 index, uint32 table);
uint32 sub_8002ED34(uint32 object, uint32 previous);
uint32 sub_8002EE94(uint32 object, uint32 controls);
uint32 sub_8002EFE0(uint32 object, uint32 input);
uint32 sub_8002F9BC(uint32 object);
uint32 sub_80031634(uint32 object, uint32 mode, uint32 value);
uint32 sub_80031864(uint32 object, uint32 mode, uint32 value);
uint32 sub_8003302C(uint32 object, uint32 mode, uint32 value);
uint32 sub_800336FC(uint32 object, uint32 mode, uint32 value);
uint32 sub_80034920(uint32 object, uint32 mode, uint32 value);
uint32 sub_8003565C(uint32 weapon, uint32 mode, uint32 value);
uint32 sub_8003C288(uint32 object, uint32 descriptor);
uint32 sub_8003C61C(uint32 object, uint32 mode, uint32 value);
uint32 sub_8003CF90(uint32 mask, uint32 source, uint32 incoming_v1);
uint32 sub_8003D0D0(uint32 mask, uint32 source);
uint32 sub_8003D188(uint32 object, uint32 weapon);
uint32 sub_8003D1E8(uint32 kind);
uint32 sub_8003D214(uint32 object, uint32 mode, uint32 ticks);
uint32 sub_8003E2C4(uint32 object, uint32 incoming_v0);
uint32 sub_8003E2FC(uint32 object);
uint32 sub_8003E520(uint32 model);
void sub_8003E730(uint32 object, uint32 incoming_s1);
sint32 sub_8003E80C(uint32 object, uint32 mode);
uint32 sub_8003EE88(uint32 object, uint32 mode, uint32 ticks);
uint32 sub_8004042C(uint32 object, uint32 mode);
void sub_80040E38(uint32 object);
void sub_80040E5C(uint32 object);
void sub_80041C5C(uint32 object);
void sub_80041FD4(void);
uint32 sub_800434D0(uint32 matrix, uint32 vector, uint32 destination);
uint32 sub_8004352C(uint32 matrix, uint32 input, uint32 output);
uint32 sub_80043754(uint32 matrix, uint32 scale, uint32 output);
uint32 sub_80043C34(uint32 command, const uint8 *response);
sint32 sub_80043EF0(void);
uint32 sub_80044080(uint32 enabled, uint32 volume, uint32 setting);
uint32 sub_800441F8(void);
uint32 sub_80044360(uint32 path);
void sub_8004454C(uint32 voice, uint32 table, uint32 index);
void sub_80044550(uint32 voice, uint32 table, uint32 index, uint32 volume);
void sub_80044F64(uint32 destination, uint32 count);
uint32 sub_80044FBC(uint32 base, uint32 bytes);
uint32 sub_800451C0(uint32 count, uint32 size);
uint32 sub_80045354(void);
uint32 sub_800466F4(uint32 source, uint32 bytes);
uint32 sub_80046C14(uint32 voice, sint32 left, sint32 right);
uint32 sub_80046C94(uint32 voice, uint32 pitch);
uint32 sub_80046D04(uint32 voice, uint32 address);
uint32 sub_80047674(uint32 left, uint32 right);
uint32 sub_80048120(uint32 incoming_v0, uint32 slot, uint32 guest_callback);
sint32 sub_8004938C(uint32 volume);
sint32 sub_80049534(uint32 position);
sint32 sub_800495B4(void);
void sub_8004BA34(uint32 first, uint32 second, uint32 third);
uint32 sub_8004D314(uint32 matrix, uint32 translation);
void sub_8004D524(uint32 x, uint32 y);
void sub_8004D544(uint32 projection);
sint32 sub_8004F1E8(void);
sint32 sub_80052384(uint32 first, uint32 second, uint32 count);
uint32 sub_80053A24(void);
void sub_80053A34(void);
uint32 sub_800541AC(void);
uint32 sub_800541D8(uint32 *registers);
uint32 sub_80054240(uint32 *registers, uint32 incoming_s3);
uint32 sub_800544D0(uint32 *registers);
uint32 sub_800546E4(uint32 *registers, uint32 incoming_s3);
sint32 sub_800547AC(uint32 *registers);
sint32 sub_80054984(uint32 *registers);
uint32 sub_80054BB8(uint32 *registers);
uint32 sub_80054C48(uint32 *registers);
uint32 sub_800555F4(uint32 *registers);
uint32 sub_80055634(uint32 *registers);
uint32 sub_8005570C(uint32 *registers);
uint32 sub_800557CC(uint32 *registers);
uint32 sub_80055858(uint32 *registers, uint32 incoming_s3);

uint32 sub_8001910C(uint32 object);
uint32 sub_80029DEC(void);
void sub_80044394(uint32 sound);

uint32 sub_801001EC(uint32 tree, uint32 node);
uint32 sub_80102334(uint32 base);

uint32 sub_80101A30(uint32 base, uint32 count, uint32 text);
uint32 sub_80102264(uint32 base);

uint32 sub_8010223C(uint32 base);
uint32 sub_8010DC18(uint32 base, uint32 asset, uint32 x, uint32 y, uint32 flags);

uint32 sub_80103544(uint32 base, uint32 character);
uint32 build_native_sprite_packet(uint8 *packet, const uint8 *texture);

void sub_80012710(void);
void sub_8001D404(uint32 light, uint32 vector, uint32 color);
uint32 sub_80021DB0(uint32 position);
void sub_80025B20(SVECTOR *output, const SVECTOR *first, const SVECTOR *second, uint32 output_uv, uint32 first_uv, uint32 second_uv, uint32 factor);
void sub_80025BC0(uint32 primitive, const SVECTOR *a, const SVECTOR *b, const SVECTOR *c, uint32 winding);
uint32 sub_8002E604(uint32 object, uint32 value);
uint32 sub_8003CE24(uint32 flags, uint32 incoming_v1);
void sub_8010131C(uint32 base, uint32 model, V8LoadColorCallback callback);
uint32 sub_80101390(uint32 object);
void sub_8010167C(uint32 base, const char *filename, uint32 text, uint32 flags);
void sub_8010238C(uint32 base);
uint32 sub_801024BC(uint32 base);
uint32 sub_8010266C_SHELL(uint32 base);
void sub_80104C88(uint32 x, uint32 y, uint32 width, uint32 filled, uint32 *background, uint32 *foreground);
uint32 sub_80104D24(uint32 base, uint32 excluded, uint32 confirm);
uint32 sub_8010C784(uint32 module_base);

#endif

uint32 sub_80018F7C(uint32 overlay, uint32 *ordering);
uint32 sub_80019C64(uint32 font, uint32 text, uint32 rectangle, uint32 flags, uint32 *ordering, uint32 incoming_t0, uint32 incoming_s1);
uint32 sub_80019D10(uint32 message, uint32 font, uint32 *ordering, uint32 ticks);

void sub_80012828(uint32 display, uint32 draw, uint32 *ordering, uint32 end);
uint32 sub_80022BA8(const char *message, uint32 text, uint32 flags);

void sub_800227A4(uint32 mask);
void sub_8002B7BC(uint32 player, uint32 matrix, uint32 *ordering);

uint32 sub_8002A598(void);
uint32 sub_8002AF98(uint32 player, uint32 view, uint32 *ordering);

void render_node_tree(uint32 object, const MATRIX *parent_matrix);
uint32 render_object(uint32 object);

sint32 sub_8001E6DC(uint32 box, uint32 box_matrix, const uint32 *plane, uint32 plane_matrix);

uint32 allocate_callback_object(uint32 callback, uint32 asset, uint32 kind, uint32 flags);
uint32 sub_80021E5C(uint32 source, sint32 kind);
uint32 sub_80021F30(uint32 record);
uint32 sub_80021FD8(sint32 identifier);

void sub_8002AD30(uint32 player, uint32 *ordering, sint32 x, sint32 y);

uint32 sub_8002C59C(uint32 object, uint32 controls);

uint32 rotate_contact_normal(uint32 matrix, uint32 normal, uint32 guest_output, sint32 *host_output);

void v8_native_bind_level_image(const char *path, uint32 module);
sint32 v8_native_try_level_callback(uint32 callback, uint32 object, uint32 mode, uint32 value, uint32 *result);
