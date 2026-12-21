APP_NAME := speech_demo
HB_AUDIO := 1
ifeq ($(RA_SOURCE),)
SRCS := speech_demo.c
RAW_SURFACE := 1
else
LV_SURFACE := 1
SRCS := chapter.c $(RA_SOURCE)/core/readalong.c $(RA_SOURCE)/ui/ra_ui.c \
        $(RA_SOURCE)/ui/ra_theme.c $(wildcard $(RA_SOURCE)/ui/fonts/*.c)
EXTRA_CFLAGS += -I$(RA_SOURCE)/core -I$(RA_SOURCE)/ui -I$(RA_SOURCE)/ui/fonts
endif
include ../../sdk/hb_app.mk
