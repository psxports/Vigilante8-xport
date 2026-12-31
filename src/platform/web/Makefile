PROJECT_ROOT := ../../..
SHORT_NAME := V8
FULL_NAME := Vigilante 8
APP_DEFINES := -DXPORT_NATIVE_CD=1 -DMDEC_CUSTOM=1 -DXPORT_PAD_STATE_PSYQ43 -DXPORT_PAD_DEFAULT_ANALOG=1 -DFIELD_RATE=60 -DWND_WIDTH=960 -DWND_HEIGHT=720 -DWND_TITLE='"Vigilante 8 (xport)"'
ifeq ($(USE_NET),1)
APP_DEFINES += -DXPORT_VRAM_HEIGHT=1024 -DXPORT_SPU_RAM_SIZE=0x100000u
endif
APP_SOURCES := \
	../../game.c \
	../../hd.c \
	../../object.c \
	../../fixed_math.c \
	../../audio.c \
	../../dll/shell.c \
	../../input.c \
	../../profile.c \
	../../video.c \
	../../camera.c \
	../../scene.c \
	../../texture.c \
	../../vram.c \
	../../font.c \
	../../text.c \
	../../hud.c \
	../../asset_stream.c \
	../../model.c \
	../../resource.c \
	../../dll/skiresrt.c \
	../../dll/oilfield.c \
	../../transition.c \
	../../navigation.c \
	../../terrain.c \
	../../vehicle_physics.c \
	../../vehicle_death.c \
	../../vehicle_damage.c \
	../../saucer.c \
	../../vehicle.c \
	../../level.c \
	../../dll/load.c \
	../../movie.c \
	../../vehicle_control.c \
	../../collision.c \
	../../dll/canynlnd.c \
	../../dll/casnocty.c \
	../../effect.c \
	../../projectile.c \
	../../weapon.c \
	../../weapon_scatter.c \
	../../weapon_quake.c \
	../../weapon_trail.c \
	../../weapon_special.c \
	../../pickup.c \
	../../dll/hoovrdam.c \
	../../dll/vallyfrm.c \
	../../dll/wildwest.c \
	../../pause.c \
	../../results.c \
	../../dll/scrtbase.c \
	../../dll/airgrave.c \
	../../dll/sandfact.c \
	../../road.c \
	../../weapon_swarm.c \
	../../weapon_cloud.c \
	../../weapon_emitter.c \
	../../weapon_delayed.c \
	../../weapon_critter.c \
	../../weapon_pinball.c \
	$(if $(filter 1,$(USE_NET)),../../online.c ../../online_ui.c ../../online_game.c ../../online_world.c)

WEB_EXCLUDE_FILES := DATA/REDBOOK/*.RAW \
	BOOT/SLUS_005.10 \
	DATA/SLUS_005.10 \
	DATA/SHELL/LOAD.DLL \
	DATA/SHELL/SHELL.DLL \
	DATA/TERRAIN/AIRGRAVE.DLL \
	DATA/TERRAIN/CANYNLND.DLL \
	DATA/TERRAIN/CASNOCTY.DLL \
	DATA/TERRAIN/HOOVRDAM.DLL \
	DATA/TERRAIN/OILFIELD.DLL \
	DATA/TERRAIN/SANDFACT.DLL \
	DATA/TERRAIN/SCRTBASE.DLL \
	DATA/TERRAIN/SKIRESRT.DLL \
	DATA/TERRAIN/VALLYFRM.DLL \
	DATA/TERRAIN/WILDWEST.DLL
include ../../../../xport/src/platform/web/Makefile
