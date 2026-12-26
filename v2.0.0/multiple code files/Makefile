CXX = clang++
# 开发构建：存档固定写入仓库根目录的 saves/，与启动时 cwd 无关。
PROJECT_SAVE_DIR := $(abspath ../../saves)
CXXFLAGS = -std=c++11 -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -D_THREAD_SAFE \
           -DSFSS_PROJECT_SAVE_DIR='"$(PROJECT_SAVE_DIR)"'
LDFLAGS = -L/opt/homebrew/lib -lSDL2
TARGET = shooter

all: $(TARGET)

$(TARGET): main.cpp types.h constants.h art_fx.h demo_stroke_font.h font.h renderer.h audio.h floating_text.h \
		dialogue.h narration.h particles.h aim_assist.h player.h ship_art.h bullets.h \
		ch1/ch1_shockwave.h ch1/ch1_aliens.h ch1/ch1_boss.h ch1/ch1_background.h \
		ch2/ch2_background.h ch2/ch2_shooter_base.h ch2/ch2_hud.h \
		ch2/ch2_danmaku.h ch2/ch2_aliens.h ch2/ch2_sphere_boss.h \
		ch2/ch2_skill_orb.h ch2/ch2_pulse.h \
		ch2/ch2_gate.h ch2/ch2_airlock.h ch2/ch2_lab.h ch2/ch2_boss.h \
		ch2/ch2_wingman.h ch2/ch2_ending.h \
		ch2/ch2_ending_fx.h ch2/ch2_cutscene_audio.h \
		ch3/ch3_types.h ch3/ch3_rooms.h ch3/ch3_mirror.h ch3/ch3_crystal.h \
		ch3/ch3_paint.h ch3/ch3_scenes_1a1b.h ch3/ch3_art.h \
		ch3/ch3_map.h ch3/ch3_cinema.h ch3/ch3_audio.h \
		ch3/ch3_glass_palace.h ch3/ch3_glass_palace_explore.inc ch3/ch3_glass_palace_boss.inc \
		ch4/ch4_nest.h \
		chapter_manager.h ui.h ui_style.h save_system.h save_menu.h game.h
	$(CXX) $(CXXFLAGS) main.cpp -o $(TARGET) $(LDFLAGS)

clean:
	rm -f $(TARGET)

.PHONY: all clean
