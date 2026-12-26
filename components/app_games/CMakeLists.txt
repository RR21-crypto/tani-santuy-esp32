# REQUIRES must not depend on CONFIG_*: ESP-IDF reads it before the configuration is known.
set(srcs)
set(whole)
if(CONFIG_ANNA_APP_GAMES)
    set(srcs "games_app.c"
             "farm/farm_art.c"
             "farm/farm_game.c"
             "farm/farm_logic.c"
             "farm/farm_mg.c"
             "farm/farm_minigame.c"
             "farm/farm_world.c")
    set(whole WHOLE_ARCHIVE)
endif()

idf_component_register(SRCS ${srcs}
                       INCLUDE_DIRS "." "farm"
                       REQUIRES hub_core hub_services hub_ui hub_dev esp32_s3_touch_lcd_4
                                esp_lcd esp_timer nvs_flash lvgl
                       ${whole})
