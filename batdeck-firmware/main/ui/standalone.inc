// A separate screen keeps offline touches away from cached PC shortcuts.
lv_obj_t *desk_hint, *desk_actions[4], *desk_words[4], *desk_tabs[3];
lv_obj_t *desk_mode_caption=nullptr,*desk_badge=nullptr,*desk_badge_caption=nullptr,*desk_badge_icon=nullptr,*desk_meridiem=nullptr;
bool setting_clock = false;
int setting_minutes = 0;

void desk_text(lv_obj_t *object, const char *text) {
    if (strcmp(lv_label_get_text(object), text)) lv_label_set_text(object, text);
}

void desk_press(lv_event_t *event) {
    if (desk.linked || deck_model_dimmed()) return;
    const auto now = millis();
    auto *button = static_cast<lv_obj_t *>(lv_event_get_target(event));
    for (int i = 0; i < 3; ++i) {
        if (button != desk_tabs[i]) continue;
        setting_clock = false;
        desk.select(static_cast<Standalone::Page>(i), now);
        return;
    }
    if (desk.page == Standalone::Clock) {
        if (!setting_clock) {
            setting_minutes = desk.localMinutes < 0 ? 0 : desk.minutes(now);
            setting_clock = true;
        } else if (button == desk_actions[0]) {
            setting_minutes = (setting_minutes + 60) % 1440;
        } else if (button == desk_actions[1]) {
            setting_minutes = setting_minutes / 60 * 60 + (setting_minutes + 1) % 60;
        } else {
            if (button == desk_actions[2]) desk.setClock(setting_minutes / 60, setting_minutes % 60, now);
            setting_clock = false;
        }
    } else if (button == desk_actions[0]) desk.toggle(now);
    else if (button == desk_actions[1]) desk.reset();
    else desk.adjust(button == desk_actions[2] ? -1 : 1);
}

lv_obj_t *desk_button(int x, int y, int width, const char *text, lv_obj_t **words) {
    auto *button = box(offline_screen, x, y, width, sc(72), sc(16), Card);
    lv_obj_set_clickable(button, true);
    lv_obj_set_style_bg_color(button, lv_color_hex(RailOn), LV_STATE_PRESSED);
    auto *caption = label(button, text, 0, 0, width, fit(&fq_font_dejavu_bold_24), Text);
    lv_obj_set_style_text_align(caption, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_center(caption);
    if (words) *words = caption;
    lv_obj_add_event_cb(button, desk_press, LV_EVENT_CLICKED, nullptr);
    return button;
}

void build_standalone() {
    offline_screen = lv_obj_create(nullptr);
    flat(offline_screen, Bg);
    if(command_screen()){
        const auto &t=current_theme();set_color(offline_screen,LV_STYLE_BG_COLOR,t.background);
        const char *tabs[]={"Clock","Stopwatch","Timer"};
        for(int i=0;i<3;++i){desk_tabs[i]=cc_large_button(offline_screen,23+i*253,20,245,52,tabs[i],t.tile,t.text);lv_obj_add_event_cb(desk_tabs[i],desk_press,LV_EVENT_CLICKED,nullptr);}
        desk_mode_caption=label(offline_screen,"LOCAL TIME",94,174,450,&cc_b15,view_muted());
        offline_clock=label(offline_screen,"--:--",94,193,450,&cc_mono73,t.text);
        desk_hint=label(offline_screen,"",94,282,470,&cc_r17,view_muted());desk_meridiem=label(offline_screen,"",374,230,100,&cc_b17,view_muted());
        desk_badge=box(offline_screen,578,171,126,126,63,t.background);cc_border(desk_badge,t.outline,63);
        desk_badge_icon=glyph(desk_badge,"lc:e1e0",63,51,38,t.accent);
        desk_badge_caption=label(desk_badge,"LOCAL",0,78,126,&cc_b17,t.accent);lv_obj_set_style_text_align(desk_badge_caption,LV_TEXT_ALIGN_CENTER,0);
        for(int i=0;i<4;++i){desk_actions[i]=cc_large_button(offline_screen,23+i*190,397,181,64,"",t.pressed,t.text);desk_words[i]=lv_obj_get_child(desk_actions[i],0);lv_obj_add_event_cb(desk_actions[i],desk_press,LV_EVENT_CLICKED,nullptr);}
        return;
    }
    auto *title = label(offline_screen, "BATDECK  /  STANDALONE", 0, sc(32), W, &fq_font_dejavu_bold_24, Muted);
    lv_obj_set_style_text_align(title, LV_TEXT_ALIGN_CENTER, 0);
    const char *tabs[] = {"Clock", "Stopwatch", "Timer"};
    for (int i = 0; i < 3; ++i)
        desk_tabs[i] = desk_button(W * i / 3 + sc(24), sc(96), W / 3 - sc(48), tabs[i], nullptr);
    offline_clock = label(offline_screen, "--:--", 0, sc(222), W, &deck_mono_72, Text);
    desk_hint = label(offline_screen, "", 0, sc(340), W, fit(&fq_font_dejavu_24), Muted);
    for (auto *item : {offline_clock, desk_hint}) lv_obj_set_style_text_align(item, LV_TEXT_ALIGN_CENTER, 0);
    for (int i = 0; i < 4; ++i)
        desk_actions[i] = desk_button(0, sc(435), W / 4 - sc(24), "", &desk_words[i]);
}

void update_standalone(bool linked) {
    const auto now = millis();
    if (desk.linked != linked) {
        desk.link(linked, now);
        setting_clock = false;
        close_quick_settings();
        close_about();
        close_notice();
        confirm_stop();
        deck_model_set_screen(DECK_SCREEN_DECK);
        if (!boot) lv_screen_load(linked ? screen : offline_screen);
        if (linked) {
            set_view(ViewDashboard);
            deck_model_queue_line("{\"type\":\"nav\",\"do\":\"home\"}");
        }
    }
    if (desk.finished(now)) deck_model_request_wake();
    const bool sleep = desk.sleepDue(now);
    standalone_sleep.store(sleep);
    if (linked || sleep) return;

    const bool clock = desk.page == Standalone::Clock;
    const bool timer = desk.page == Standalone::Timer;
    char reading[32];
    const char *hint = "";
    const char *actions[] = {desk.running ? "Pause" : "Start", "Reset", "- 1 min", "+ 1 min"};
    int count = timer && !desk.running ? 4 : 2;
    if (clock) {
        const int value = setting_clock ? setting_minutes : desk.minutes(now);
        if (setting_clock || desk.localMinutes >= 0) {
            snprintf(reading, sizeof(reading), "%02d:%02d", value / 60, value % 60);
            hint = setting_clock ? "Set local time" : "Local time";
        } else {
            const char *time = time_service_time_text();
            if(command_screen())snprintf(reading,sizeof(reading),"%s",time);else snprintf(reading, sizeof(reading), "%s %s", time, time_service_meridiem());
            hint = strcmp(time, "--:--") ? time_service_date_text() : "Set the time to start the clock";
        }
        count = setting_clock ? 4 : 1;
        actions[0] = setting_clock ? "Hour +" : "Set time";
        actions[1] = "Minute +";
        actions[2] = "Save";
        actions[3] = "Cancel";
    } else {
        const unsigned seconds = desk.seconds(now);
        snprintf(reading, sizeof(reading), "%02u:%02u:%02u", seconds / 3600, seconds / 60 % 60, seconds % 60);
        hint = desk.expired ? "Time is up" : desk.running ? "Running" : desk.elapsed ? "Paused" : "Ready";
    }
    if(command_screen()&&desk_mode_caption){
        const auto &t=current_theme();
        set_color(offline_screen,LV_STYLE_BG_COLOR,t.background);set_color(offline_clock,LV_STYLE_TEXT_COLOR,t.text);set_color(desk_hint,LV_STYLE_TEXT_COLOR,view_muted());
        desk_text(desk_mode_caption,clock?(setting_clock?"SET LOCAL TIME":"LOCAL TIME"):timer?"COUNTDOWN":"ELAPSED TIME");
        set_color(desk_mode_caption,LV_STYLE_TEXT_COLOR,view_muted());
        set_color(desk_badge,LV_STYLE_BG_COLOR,t.background);set_color(desk_badge,LV_STYLE_BORDER_COLOR,t.outline);
        set_color(desk_badge_icon,LV_STYLE_TEXT_COLOR,t.accent);set_color(desk_badge_caption,LV_STYLE_TEXT_COLOR,t.accent);
        char icon_text[5]{};if(deck_lucide_glyph(clock?"lc:e1e0":timer?"lc:e1d9":"lc:e1e0",icon_text))desk_text(desk_badge_icon,icon_text);
        desk_text(desk_badge_caption,clock?"LOCAL":desk.expired?"DONE":desk.running?"RUNNING":desk.elapsed?"PAUSED":"READY");
        desk_text(offline_clock,reading);desk_text(desk_hint,setting_clock?"Adjust hour and minute":hint);desk_text(desk_meridiem,clock&&!setting_clock&&desk.localMinutes<0?time_service_meridiem():"");set_color(desk_meridiem,LV_STYLE_TEXT_COLOR,view_muted());
        for(int i=0;i<3;++i){const bool active=i==desk.page;set_color(desk_tabs[i],LV_STYLE_BG_COLOR,active?t.accent:t.tile);set_color(desk_tabs[i],LV_STYLE_BORDER_COLOR,t.outline);
            set_color(lv_obj_get_child(desk_tabs[i],0),LV_STYLE_TEXT_COLOR,active?t.background:t.text);}
        const int w=(W-46-(count-1)*10)/count;
        for(int i=0;i<4;++i){
            lv_obj_set_hidden(desk_actions[i],i>=count);if(i>=count)continue;
            lv_obj_set_pos(desk_actions[i],23+i*(w+10),397);lv_obj_set_width(desk_actions[i],w);lv_obj_set_width(desk_words[i],w-12);lv_obj_center(desk_words[i]);desk_text(desk_words[i],actions[i]);
            const bool primary=setting_clock?i==2:!clock&&i==0;
            set_color(desk_actions[i],LV_STYLE_BG_COLOR,primary?t.accent:t.pressed);set_color(desk_actions[i],LV_STYLE_BORDER_COLOR,t.outline);set_color(desk_words[i],LV_STYLE_TEXT_COLOR,primary?t.background:t.text);
        }
        return;
    }
    desk_text(offline_clock, reading);
    desk_text(desk_hint, hint);
    for (int i = 0; i < 3; ++i)
        set_color(desk_tabs[i], LV_STYLE_BG_COLOR, i == desk.page ? PressedBg : Card);
    for (int i = 0; i < 4; ++i) {
        lv_obj_set_hidden(desk_actions[i], i >= count);
        if (i >= count) continue;
        lv_obj_set_x(desk_actions[i], (W - count * W / 4) / 2 + i * W / 4 + sc(12));
        desk_text(desk_words[i], actions[i]);
    }
}
