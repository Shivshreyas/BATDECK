/* Dashboard widgets share the UI task and existing model/host protocols. */
lv_obj_t *dash_time=nullptr,*dash_title=nullptr,*dash_play=nullptr;
lv_obj_t *dash_weather=nullptr,*dash_weather_icon=nullptr,*dash_volume=nullptr,*dash_volume_value=nullptr;
ImageTile dash_art,dash_app_images[3];
lv_obj_t *dash_app_fallbacks[3]{},*dash_weather_city=nullptr,*dash_weather_pill=nullptr;
char dash_app_icon_ids[3][16]{};
uint32_t dash_app_generation=0;

lv_obj_t *dash_media,*dash_timer,*dash_event,*dash_output_menu;
lv_obj_t *dash_countdown,*dash_timer_toggle,*dash_event_title,*dash_event_time,*dash_app_labels[3];
lv_obj_t *dash_drawer=nullptr;
bool timer_running=false;
uint32_t timer_deadline=0,timer_remaining=1500000;
char dash_output_revision[9]{},dash_output_names[400]{};
lv_obj_t *dash_placeholder=nullptr,*dash_progress=nullptr,*dash_position=nullptr,*dash_duration=nullptr;
char dash_art_id[16]{};
uint32_t dash_art_generation=0,dash_art_retry=0;
uint32_t dashboard_poll_at=0,dashboard_volume_hold=0,dashboard_volume_sent=0;

void dashboard_text(lv_obj_t *object,const char *text) {
    if(object&&strcmp(lv_label_get_text(object),text))lv_label_set_text(object,text);
}

void use_dashboard_surface(lv_obj_t *object) {
    lv_obj_remove_local_style_prop(object,LV_STYLE_BG_COLOR,0);
    lv_obj_add_style(object,&dashboard_surface_style,0);
}

lv_obj_t *dashboard_card(lv_obj_t *area,int x,int y,int w,int h) {
    auto *card=box(area,x,y,w,h,18,Card);
    use_dashboard_surface(card);
    return card;
}

lv_obj_t *material_slider(lv_obj_t *parent,int width,uint32_t color,uint32_t track) {
    auto *slider=lv_slider_create(parent);lv_obj_set_pos(slider,22,99);lv_obj_set_size(slider,width-44,10);
    lv_slider_set_range(slider,0,100);
    lv_obj_set_style_radius(slider,14,LV_PART_MAIN);lv_obj_set_style_bg_color(slider,lv_color_hex(track),LV_PART_MAIN);
    lv_obj_set_style_bg_opa(slider,LV_OPA_COVER,LV_PART_MAIN);
    lv_obj_set_style_bg_color(slider,lv_color_hex(color),LV_PART_INDICATOR);lv_obj_set_style_radius(slider,14,LV_PART_INDICATOR);
    lv_obj_set_style_opa(slider,LV_OPA_TRANSP,LV_PART_KNOB);
    lv_obj_set_style_pad_all(slider,0,LV_PART_MAIN);
    lv_obj_set_ext_click_area(slider,17);
    return slider;
}

void dashboard_volume_changed(lv_event_t *event) {
    if(!deck_model_host_linked(HostTimeoutMs))return;
    const int level=lv_slider_get_value(dash_volume);
    char shown[16];snprintf(shown,sizeof(shown),"%d%%",level);dashboard_text(dash_volume_value,shown);
    const bool released=lv_event_get_code(event)==LV_EVENT_RELEASED;
    dashboard_volume_hold=millis()+1500;
    if(!released&&millis()-dashboard_volume_sent<120)return;
    dashboard_volume_sent=millis();char line[96];
    snprintf(line,sizeof(line),"{\"type\":\"fader\",\"id\":\"speaker\",\"level\":%d}",level);deck_model_queue_line(line);
}

void dashboard_media_pressed(lv_event_t *event) {
    if(!deck_model_host_linked(HostTimeoutMs))return;
    const char *operations[]={"mediaprev","playpause","medianext"};
    const int i=slot_of(event);if(i<0||i>2)return;
    char line[96];snprintf(line,sizeof(line),"{\"type\":\"dashboard-media\",\"do\":\"%s\"}",operations[i]);deck_model_queue_line(line);
}

void dashboard_set_focus(bool focus) {
    if(!dash_media)return;
    const bool changed=dashboard_focus!=focus;
    dashboard_focus=focus;
    lv_obj_set_hidden(dash_media,focus);
    for(auto *object:{dash_timer,dash_event})lv_obj_set_hidden(object,!focus);
    refresh_command_rail();
    if(changed){
        animate_navigation(focus?dash_timer:dash_media,[](void *obj,int32_t x){
            lv_obj_set_style_translate_x(static_cast<lv_obj_t*>(obj),x,0);
        },focus?24:-24);
    }
}

lv_obj_t *dashboard_button(lv_obj_t *parent,int x,int y,int w,int h,const char *name) {
    auto *button=lv_button_create(parent);flat(button,Card);
    use_dashboard_surface(button);
    lv_obj_set_pos(button,x,y);lv_obj_set_size(button,w,h);lv_obj_set_style_radius(button,12,0);
    auto *caption=label(button,name,0,0,w,&deck_satoshi_16,Text);
    lv_obj_set_style_text_align(caption,LV_TEXT_ALIGN_CENTER,0);lv_obj_center(caption);
    return button;
}

void apply_dashboard_theme() {
    const auto &theme=KeyThemes[key_theme];
    auto *root=views[ViewDashboard];
    lv_obj_set_style_bg_color(root,lv_color_hex(theme.background),0);
    lv_obj_set_style_bg_opa(root,LV_OPA_COVER,0);
    lv_style_set_bg_color(&dashboard_surface_style,lv_color_hex(theme.tile));
    lv_obj_report_style_change(&dashboard_surface_style);
    lv_obj_set_style_bg_color(dash_drawer,lv_color_hex(theme.background),0);
    lv_obj_set_style_bg_color(dash_weather_pill,lv_color_hex(theme.pressed),0);
    for(int i=1;i<=3;++i){
        auto *button=dashboard_controls[i];
        lv_obj_set_style_bg_color(button,lv_color_hex(0xECEEF0),0);
        lv_obj_set_style_bg_opa(button,i==2?LV_OPA_COVER:LV_OPA_TRANSP,0);
        lv_obj_set_style_text_color(lv_obj_get_child(button,0),lv_color_hex(i==2?0x1C1E20:0xECEEF0),0);
    }
    lv_obj_set_style_bg_color(dash_output_menu,lv_color_hex(theme.background),0);
    lv_obj_set_style_border_color(dash_output_menu,lv_color_hex(theme.outline),0);
    auto *list=lv_dropdown_get_list(dash_output_menu);
    lv_obj_set_style_bg_color(list,lv_color_hex(theme.tile),0);
    lv_obj_set_style_bg_color(list,lv_color_hex(theme.pressed),LV_PART_SELECTED);
    lv_obj_set_style_bg_color(dash_progress,lv_color_hex(theme.outline),LV_PART_MAIN);
    lv_obj_set_style_bg_color(dash_progress,lv_color_hex(theme.accent),LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(dash_volume,lv_color_hex(theme.background),LV_PART_MAIN);
    lv_obj_set_style_bg_color(dash_volume,lv_color_hex(theme.accent),LV_PART_INDICATOR);
    dashboard_set_focus(dashboard_focus);
}

void build_dashboard() {
    auto *root=views[ViewDashboard];lv_obj_set_gesture_bubble(root,false);
    const int width=W-Rail,height=H,far_width=width/3+9;
    const int half=width-far_width,far=half,top=height;
    auto *area=clear_box(root,0,0,width,height);
    dash_media=dashboard_card(area,0,0,half,top);
    lv_obj_set_style_radius(dash_media,0,0);
    dash_art.widget=lv_image_create(dash_media);
    lv_obj_set_size(dash_art.widget,half,top);
    lv_obj_set_style_image_opa(dash_art.widget,LV_OPA_40,0);
    lv_image_set_inner_align(dash_art.widget,LV_IMAGE_ALIGN_COVER);
    lv_obj_set_clickable(dash_art.widget,false);
    lv_obj_set_hidden(dash_art.widget,true);
    auto *scrim=box(dash_media,0,0,half,top,0,0x11131B);
    lv_obj_set_style_bg_opa(scrim,LV_OPA_80,0);
    lv_obj_set_style_bg_grad_color(scrim,lv_color_hex(0x11131B),0);
    lv_obj_set_style_bg_main_opa(scrim,LV_OPA_TRANSP,0);
    lv_obj_set_style_bg_grad_dir(scrim,LV_GRAD_DIR_VER,0);
    label(dash_media,"NOW PLAYING",32,top-198,half-64,&deck_satoshi_16,Muted);
    dash_placeholder=label(dash_media,LV_SYMBOL_AUDIO,0,12,half,&lv_font_montserrat_32,Soft);
    lv_obj_set_style_text_align(dash_placeholder,LV_TEXT_ALIGN_CENTER,0);
    dash_title=label(dash_media,"No media playing",32,top-174,half-64,&deck_satoshi_bold_30,Text);
    const int start=24;
    const char *transport[]={"lc:e15f","lc:e13c","lc:e160"};
    for(int i=0;i<3;++i){
        const int size=i==1?64:48;
        auto *button=lv_button_create(dash_media);
        flat(button,Card);
        lv_obj_set_pos(button,start+(i==0?0:i==1?62:142),top-120+(64-size)/2);
        lv_obj_set_size(button,size,size);
        lv_obj_set_style_radius(button,LV_RADIUS_CIRCLE,0);
        auto *icon=glyph(button,transport[i],size/2,size/2,28,Text);
        if(i==1)dash_play=icon;
        lv_obj_add_event_cb(button,dashboard_media_pressed,LV_EVENT_CLICKED,slot_data(i));dashboard_controls[i+1]=button;
    }
    dash_progress=lv_bar_create(dash_media);lv_obj_set_clickable(dash_progress,false);
    lv_obj_set_pos(dash_progress,32,top-47);lv_obj_set_size(dash_progress,half-64,4);
    lv_bar_set_range(dash_progress,0,1000);
    lv_obj_set_style_bg_color(dash_progress,lv_color_hex(Line),LV_PART_MAIN);
    lv_obj_set_style_bg_color(dash_progress,lv_color_hex(0xB9CAFF),LV_PART_INDICATOR);
    dash_position=label(dash_media,"",32,top-38,half/2-32,&deck_satoshi_16,Soft);
    dash_duration=label(dash_media,"",half/2,top-38,half/2-32,&deck_satoshi_16,Soft);
    lv_obj_set_style_text_align(dash_duration,LV_TEXT_ALIGN_RIGHT,0);
    for(auto *widget:{dash_progress,dash_position,dash_duration})lv_obj_set_hidden(widget,true);

    dash_timer=dashboard_card(area,16,20,half-32,top-174);
    label(dash_timer,"Focus session",16,38,half-64,&deck_satoshi_16,Muted);
    dash_countdown=label(dash_timer,"25:00",0,102,half-32,&deck_mono_72,Text);
    lv_obj_set_style_text_align(dash_countdown,LV_TEXT_ALIGN_CENTER,0);
    auto *reset=dashboard_button(dash_timer,half/2-121,top-242,98,42,"Reset");
    auto *toggle=dashboard_button(dash_timer,half/2-9,top-242,98,42,"Start");
    dash_timer_toggle=lv_obj_get_child(toggle,0);
    dashboard_controls[9]=reset;dashboard_controls[10]=toggle;
    lv_obj_add_event_cb(reset,[](lv_event_t *){timer_running=false;timer_remaining=1500000;dashboard_poll_at=0;},LV_EVENT_CLICKED,nullptr);
    lv_obj_add_event_cb(toggle,[](lv_event_t *){
        if(timer_running){const int32_t left=static_cast<int32_t>(timer_deadline-millis());timer_remaining=left>0?left:0;}
        else{if(!timer_remaining)timer_remaining=1500000;timer_deadline=millis()+timer_remaining;}
        timer_running=!timer_running;dashboard_poll_at=0;
    },LV_EVENT_CLICKED,nullptr);

    auto *drawer=dash_drawer=dashboard_card(area,far,0,far_width,height);
    lv_obj_set_style_radius(drawer,0,0);
    auto *clock=clear_box(drawer,0,0,far_width,117);
    dashboard_clock_card=clock;
    dash_time=label(clock,"--:--",24,22,far_width-48,&deck_mono_40,Text);
    dash_weather_city=label(clock,"BANGALORE, IN",24,76,far_width-124,&deck_satoshi_16,Muted);
    dash_weather_pill=clear_box(clock,far_width-86,69,78,30);
    box(clock,0,115,far_width,1,0,Line);
    dash_weather_icon=label(dash_weather_pill,"",8,4,30,&deck_lucide_60,Soft);
    lv_obj_set_style_transform_scale(dash_weather_icon,88,0);
    lv_obj_set_style_transform_pivot_x(dash_weather_icon,0,0);
    lv_obj_set_style_transform_pivot_y(dash_weather_icon,0,0);
    dash_weather=label(dash_weather_pill,"--",34,8,55,&deck_satoshi_16,Text);
    const int app_y=133, app_h=55, app_pitch=70;
    const int audio_y=app_y+2*app_pitch+app_h+16, audio_w=far_width;
    auto *volume=dashboard_card(drawer,0,audio_y,audio_w,height-audio_y);
    lv_obj_set_style_radius(volume,0,0);
    dash_output_menu=lv_dropdown_create(volume);
    lv_obj_set_pos(dash_output_menu,22,15);lv_obj_set_size(dash_output_menu,audio_w-44,38);
    lv_obj_set_style_bg_color(dash_output_menu,lv_color_hex(Bg),0);
    lv_obj_set_style_text_color(dash_output_menu,lv_color_hex(Text),0);
    lv_obj_set_style_border_color(dash_output_menu,lv_color_hex(Line),0);
    lv_obj_set_style_text_font(dash_output_menu,&deck_satoshi_16,0);
    auto *list=lv_dropdown_get_list(dash_output_menu);
    lv_obj_set_style_bg_color(list,lv_color_hex(Card),0);
    lv_obj_set_style_text_color(list,lv_color_hex(Text),0);
    lv_obj_set_style_bg_color(list,lv_color_hex(RailOn),LV_PART_SELECTED);
    lv_dropdown_set_symbol(dash_output_menu,"v");
    lv_dropdown_set_options(dash_output_menu,"Unavailable");lv_obj_add_state(dash_output_menu,LV_STATE_DISABLED);
    lv_obj_add_event_cb(dash_output_menu,[](lv_event_t *){
        if(!deck_model_host_linked(HostTimeoutMs)||!dash_output_revision[0])return;
        char line[100];
        snprintf(line,sizeof(line),"{\"type\":\"dashboard-output\",\"index\":%u,\"revision\":\"%s\"}",
            static_cast<unsigned>(lv_dropdown_get_selected(dash_output_menu)),dash_output_revision);
        deck_model_queue_line(line);
    },LV_EVENT_VALUE_CHANGED,nullptr);
    dashboard_controls[8]=dash_output_menu;
    dash_event=dashboard_card(area,16,height-136,half-32,120);
    label(dash_event,"Next event",9,8,half-50,&deck_satoshi_16,Muted);
    dash_event_title=label(dash_event,"Calendar",9,30,half-50,&deck_satoshi_16,Text);
    dash_event_time=label(dash_event,"",9,54,half-50,&deck_satoshi_16,Soft);
    const int app_w=far_width-32;
    const char *apps[]={"Discord","Spotify","OBS"};
    for(int i=0;i<3;++i){
        auto *button=dashboard_button(drawer,16,app_y+i*app_pitch,app_w,app_h,apps[i]);
        lv_obj_set_style_radius(button,8,0);
        dash_app_labels[i]=lv_obj_get_child(button,0);dashboard_controls[4+i]=button;
        lv_obj_set_style_text_font(dash_app_labels[i],&deck_satoshi_16,0);
        lv_obj_set_width(dash_app_labels[i],app_w-59);
        lv_obj_set_style_text_align(dash_app_labels[i],LV_TEXT_ALIGN_LEFT,0);
        lv_obj_align(dash_app_labels[i],LV_ALIGN_LEFT_MID,51,0);
        dash_app_fallbacks[i]=glyph(button,"lc:e0ff",25,app_h/2,27,Soft);
        dash_app_images[i].widget=lv_image_create(button);
        lv_obj_set_size(dash_app_images[i].widget,30,30);
        lv_obj_align(dash_app_images[i].widget,LV_ALIGN_LEFT_MID,10,0);
        lv_image_set_inner_align(dash_app_images[i].widget,LV_IMAGE_ALIGN_CONTAIN);
        lv_obj_set_clickable(dash_app_images[i].widget,false);
        lv_obj_set_hidden(dash_app_images[i].widget,true);
        lv_obj_add_event_cb(button,[](lv_event_t *event){
            if(!deck_model_host_linked(HostTimeoutMs))return;
            char line[60];snprintf(line,sizeof(line),"{\"type\":\"dashboard-app\",\"slot\":%d}",slot_of(event));deck_model_queue_line(line);
        },LV_EVENT_CLICKED,slot_data(i));
    }

    auto *mixer=dashboard_button(volume,16,60,106,33,"MASTER");
    lv_obj_add_event_cb(mixer,[](lv_event_t *){set_view(ViewMixer);deck_model_queue_line("{\"type\":\"view\",\"v\":2}");},LV_EVENT_CLICKED,nullptr);
    dash_volume_value=label(volume,"--",audio_w/2,67,audio_w/2-22,&deck_satoshi_16,Text);
    lv_obj_set_style_text_align(dash_volume_value,LV_TEXT_ALIGN_RIGHT,0);
    dash_volume=material_slider(volume,audio_w,0xB9BCFF,0x404347);dashboard_controls[0]=dash_volume;
    for(auto code:{LV_EVENT_VALUE_CHANGED,LV_EVENT_RELEASED})lv_obj_add_event_cb(dash_volume,dashboard_volume_changed,code,nullptr);
    dashboard_set_focus(false);
    apply_dashboard_theme();
}

void update_dashboard() {
    if(!dash_time||static_cast<int32_t>(millis()-dashboard_poll_at)<0)return;
    dashboard_poll_at=millis()+250;
    dashboard_text(dash_time,time_service_time_text());
    deck_dashboard_t data{};deck_model_dashboard(&data);
    const bool linked=deck_model_host_linked(HostTimeoutMs);
    if(!linked){data.title[0]=data.artist[0]=data.artwork[0]='\0';data.duration=0;data.playing=false;data.volume=-1;}
    const auto generation=deck_image_generation();
    if(strcmp(dash_art_id,data.artwork)||dash_art_generation!=generation){
        const bool changed=strcmp(dash_art_id,data.artwork)!=0;
        if(changed||!dash_art.image){
            auto art=data.artwork[0]?deck_image_get(data.artwork):nullptr;
            lv_image_set_src(dash_art.widget,nullptr);
            lv_image_cache_drop(&dash_art.descriptor);
            dash_art.image=std::move(art);
            if(dash_art.image)image_frame(dash_art);
            lv_obj_set_hidden(dash_art.widget,!dash_art.image);
            lv_obj_set_hidden(dash_placeholder,!!dash_art.image);
        }
        snprintf(dash_art_id,sizeof(dash_art_id),"%s",data.artwork);
        dash_art_generation=generation;
    }
    if(data.artwork[0]&&!dash_art.image&&static_cast<int32_t>(millis()-dash_art_retry)>=0){
        char request[48];snprintf(request,sizeof(request),"{\"type\":\"image\",\"id\":\"%s\"}",data.artwork);
        deck_model_queue_line(request);
        dash_art_retry=millis()+15000;
    }
    lv_obj_set_hidden(dash_progress,data.duration<=0);
    lv_obj_set_hidden(dash_position,data.duration<=0);
    lv_obj_set_hidden(dash_duration,data.duration<=0);
    if(data.duration>0){
        lv_bar_set_value(dash_progress,data.position*1000/data.duration,LV_ANIM_OFF);
        char elapsed[16],total[16];
        snprintf(elapsed,sizeof(elapsed),"%d:%02d",data.position/60,data.position%60);
        snprintf(total,sizeof(total),"%d:%02d",data.duration/60,data.duration%60);
        dashboard_text(dash_position,elapsed);dashboard_text(dash_duration,total);
    }
    dashboard_text(dash_title,data.title[0]?data.title:"No media playing");
    char transport_glyph[5]{};
    if(deck_lucide_glyph(data.playing?"lc:e12e":"lc:e13c",transport_glyph))dashboard_text(dash_play,transport_glyph);
    char text[24];
    int temperature=0;
    const bool valid=sscanf(data.weather,"%d C",&temperature)==1;
    if(valid)snprintf(text,sizeof(text),"%d°C",temperature);else snprintf(text,sizeof(text),"--");
    dashboard_text(dash_weather,text);
    show_weather_icon(dash_weather_icon,valid?data.weather:"");
    if(!lv_obj_has_state(dash_volume,LV_STATE_PRESSED)&&static_cast<int32_t>(millis()-dashboard_volume_hold)>=0){
        lv_slider_set_value(dash_volume,LV_MAX(0,data.volume),LV_ANIM_OFF);
        if(data.volume<0)snprintf(text,sizeof(text),"Unavailable");else snprintf(text,sizeof(text),"%d%%%s",data.volume,data.muted?" · muted":"");
        dashboard_text(dash_volume_value,text);
        if(data.volume<0)lv_obj_add_state(dash_volume,LV_STATE_DISABLED);else lv_obj_remove_state(dash_volume,LV_STATE_DISABLED);
    }
    const bool outputs=linked&&data.output_names[0]&&data.output_revision[0];
    if(!lv_dropdown_is_open(dash_output_menu)){
        const char *options=outputs?data.output_names:"Unavailable";
        if(strcmp(options,dash_output_names)){
            lv_dropdown_set_options(dash_output_menu,options);
            snprintf(dash_output_names,sizeof(dash_output_names),"%s",options);
        }
        lv_dropdown_set_selected(dash_output_menu,outputs?data.output_selected:0);
        snprintf(dash_output_revision,sizeof(dash_output_revision),"%s",outputs?data.output_revision:"");
    }
    if(outputs)lv_obj_remove_state(dash_output_menu,LV_STATE_DISABLED);else lv_obj_add_state(dash_output_menu,LV_STATE_DISABLED);
    for(int i=0;i<3;++i){
        if(data.apps[i][0])dashboard_text(dash_app_labels[i],data.apps[i]);
        if(strcmp(dash_app_icon_ids[i],data.app_icons[i])||(!dash_app_images[i].image&&dash_app_generation!=generation)){
            auto &tile=dash_app_images[i];
            lv_image_set_src(tile.widget,nullptr);lv_image_cache_drop(&tile.descriptor);
            tile.image=data.app_icons[i][0]?deck_image_get(data.app_icons[i]):nullptr;
            if(tile.image)image_frame(tile);
            lv_obj_set_hidden(tile.widget,!tile.image);
            if(dash_app_fallbacks[i])lv_obj_set_hidden(dash_app_fallbacks[i],!!tile.image);
            snprintf(dash_app_icon_ids[i],sizeof(dash_app_icon_ids[i]),"%s",data.app_icons[i]);
        }
    }
    dash_app_generation=generation;
    dashboard_text(dash_event_title,linked&&data.event[0]?data.event:"No event");
    dashboard_text(dash_event_time,linked?data.event_time:"");
    if(timer_running){
        const int32_t left=static_cast<int32_t>(timer_deadline-millis());
        timer_remaining=left>0?left:0;
        if(!timer_remaining)timer_running=false;
    }
    const unsigned seconds=(timer_remaining+999)/1000;
    snprintf(text,sizeof(text),"%u:%02u",seconds/60,seconds%60);
    dashboard_text(dash_countdown,text);
    dashboard_text(dash_timer_toggle,timer_running?"Pause":timer_remaining==1500000?"Start":"Resume");
}
