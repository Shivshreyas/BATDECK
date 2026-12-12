/* Dashboard widgets share the UI task and existing model/host protocols. */
lv_obj_t *dash_time=nullptr,*dash_date=nullptr,*dash_title=nullptr,*dash_artist=nullptr,*dash_play=nullptr;
lv_obj_t *dash_stats[3]{},*dash_focus_stats[3]{},*dash_weather=nullptr,*dash_weather_icon=nullptr,*dash_volume=nullptr,*dash_volume_value=nullptr;
ImageTile dash_art,dash_app_images[3];
lv_obj_t *dash_app_fallbacks[3]{},*dash_weather_city=nullptr,*dash_weather_pill=nullptr;
char dash_app_icon_ids[3][16]{};
uint32_t dash_app_generation=0;
int dash_clock_width=0;
lv_obj_t *dash_media,*dash_timer,*dash_output,*dash_event,*dash_clock_stats,*dash_output_menu,*dash_output_name;
lv_obj_t *dash_countdown,*dash_timer_toggle,*dash_event_title,*dash_event_time,*dash_app_labels[3];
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
    auto *slider=lv_slider_create(parent);lv_obj_set_pos(slider,16,65);lv_obj_set_size(slider,width-32,10);
    lv_slider_set_range(slider,0,100);
    lv_obj_set_style_radius(slider,14,LV_PART_MAIN);lv_obj_set_style_bg_color(slider,lv_color_hex(track),LV_PART_MAIN);
    lv_obj_set_style_bg_opa(slider,LV_OPA_COVER,LV_PART_MAIN);
    lv_obj_set_style_bg_color(slider,lv_color_hex(color),LV_PART_INDICATOR);lv_obj_set_style_radius(slider,14,LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(slider,lv_color_hex(color),LV_PART_KNOB);lv_obj_set_style_radius(slider,3,LV_PART_KNOB);
    /* LVGL positions slider knobs from track dimensions, not style width. */
    lv_obj_set_style_pad_all(slider,0,LV_PART_KNOB);
    lv_obj_set_style_transform_width(slider,5,LV_PART_KNOB);lv_obj_set_style_transform_height(slider,10,LV_PART_KNOB);
    lv_obj_set_style_border_width(slider,3,LV_PART_KNOB);lv_obj_set_style_border_color(slider,lv_color_hex(Card),LV_PART_KNOB);
    lv_obj_set_style_pad_all(slider,0,LV_PART_MAIN);lv_obj_set_style_shadow_width(slider,0,LV_PART_KNOB);
    return slider;
}

void dashboard_quick_pressed(lv_event_t *event) {
    if(deck_model_locked()||!deck_model_host_linked(HostTimeoutMs))return;
    const char *actions[]={"{\"type\":\"dashboard-quick\",\"do\":\"screenshot\"}",
        "{\"type\":\"dashboard-quick\",\"do\":\"desktop\"}", "{\"type\":\"dashboard-quick\",\"do\":\"lock\"}"};
    const int index=slot_of(event);
    if(index>=0&&index<3)deck_model_queue_line(actions[index]);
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
    const int wide=dash_clock_width-28;
    lv_obj_set_width(dash_time,focus?wide/2:wide);
    lv_obj_set_x(dash_time,14);lv_obj_set_y(dash_time,focus?13:25);
    lv_obj_set_style_text_align(dash_time,focus?LV_TEXT_ALIGN_LEFT:LV_TEXT_ALIGN_CENTER,0);
    lv_obj_set_style_transform_scale(dash_time,focus?256:320,0);
    lv_obj_set_style_transform_pivot_x(dash_time,wide/2,0);
    lv_obj_set_width(dash_date,focus?wide/2:wide);
    lv_obj_set_x(dash_date,14);lv_obj_set_y(dash_date,focus?65:91);
    lv_obj_set_style_text_align(dash_date,focus?LV_TEXT_ALIGN_LEFT:LV_TEXT_ALIGN_CENTER,0);
    lv_obj_set_pos(dash_weather_pill,focus?dash_clock_width-132:(dash_clock_width-132)/2,focus?19:123);
    lv_obj_set_hidden(dash_weather_city,!focus);
    for(auto *object:{dash_media,dash_output})lv_obj_set_hidden(object,focus);
    for(auto *object:{dash_timer,dash_event,dash_clock_stats})lv_obj_set_hidden(object,!focus);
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
    auto *caption=label(button,name,0,0,w,&fq_font_dejavu_bold_20,Text);
    lv_obj_set_style_text_align(caption,LV_TEXT_ALIGN_CENTER,0);lv_obj_center(caption);
    return button;
}

void dashboard_build_stats(lv_obj_t *parent,int x,int y,int width,lv_obj_t **values,bool centered=false) {
    const char *names[]={"CPU","RAM","GPU"};
    for(int i=0;i<3;++i){
        const int cell=width/3;
        auto *heading=label(parent,names[i],x+i*cell,y,cell,&fq_font_dejavu_16,Muted);
        values[i]=label(parent,"--",x+i*cell,y+22,cell,centered?&fq_font_dejavu_bold_28:&fq_font_dejavu_bold_20,Text);
        if(centered){
            lv_obj_set_style_text_align(heading,LV_TEXT_ALIGN_CENTER,0);
            lv_obj_set_style_text_align(values[i],LV_TEXT_ALIGN_CENTER,0);
        }
    }
}

void apply_dashboard_theme() {
    const auto &theme=KeyThemes[key_theme];
    auto *root=views[ViewDashboard];
    lv_obj_set_style_bg_color(root,lv_color_hex(theme.background),0);
    lv_obj_set_style_bg_opa(root,LV_OPA_COVER,0);
    lv_style_set_bg_color(&dashboard_surface_style,lv_color_hex(theme.tile));
    lv_obj_report_style_change(&dashboard_surface_style);
    lv_obj_set_style_bg_color(dash_weather_pill,lv_color_hex(theme.pressed),0);
    for(int i=1;i<=3;++i){
        auto *button=dashboard_controls[i];
        lv_obj_set_style_bg_color(button,lv_color_hex(i==2?theme.accent:theme.pressed),0);
        lv_obj_set_style_text_color(lv_obj_get_child(button,0),lv_color_hex(i==2?theme.background:theme.text),0);
    }
    lv_obj_set_style_bg_color(dash_output_menu,lv_color_hex(theme.background),0);
    lv_obj_set_style_border_color(dash_output_menu,lv_color_hex(theme.outline),0);
    auto *list=lv_dropdown_get_list(dash_output_menu);
    lv_obj_set_style_bg_color(list,lv_color_hex(theme.tile),0);
    lv_obj_set_style_bg_color(list,lv_color_hex(theme.pressed),LV_PART_SELECTED);
    lv_obj_set_style_bg_color(dash_progress,lv_color_hex(theme.outline),LV_PART_MAIN);
    lv_obj_set_style_bg_color(dash_progress,lv_color_hex(theme.accent),LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(dash_volume,lv_color_hex(theme.outline),LV_PART_MAIN);
    lv_obj_set_style_bg_color(dash_volume,lv_color_hex(theme.accent),LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(dash_volume,lv_color_hex(theme.accent),LV_PART_KNOB);
    lv_obj_set_style_border_color(dash_volume,lv_color_hex(theme.tile),LV_PART_KNOB);
}

void build_dashboard() {
    auto *root=views[ViewDashboard];lv_obj_set_gesture_bubble(root,false);
    constexpr int pad=12,gap=10;
    const int width=W-2*pad,height=H-2*pad,half=(width-gap)/2;
    const int top=(height-2*gap)*43/100,middle=(height-2*gap)*24/100,bottom=height-top-middle-2*gap;
    auto *area=clear_box(root,pad,pad,width,height);
    dash_media=dashboard_card(area,0,0,half,top);
    lv_obj_set_style_clip_corner(dash_media,true,0);
    dash_art.widget=lv_image_create(dash_media);
    lv_obj_set_size(dash_art.widget,half,top);
    lv_image_set_inner_align(dash_art.widget,LV_IMAGE_ALIGN_COVER);
    lv_obj_set_clickable(dash_art.widget,false);
    lv_obj_set_hidden(dash_art.widget,true);
    auto *scrim=box(dash_media,0,0,half,top,0,0x11131B);
    lv_obj_set_style_bg_opa(scrim,LV_OPA_60,0);
    dash_placeholder=label(dash_media,LV_SYMBOL_AUDIO,0,12,half,&lv_font_montserrat_32,Soft);
    lv_obj_set_style_text_align(dash_placeholder,LV_TEXT_ALIGN_CENTER,0);
    dash_title=label(dash_media,"No media playing",14,24,half-28,&fq_font_dejavu_bold_20,Text);
    dash_artist=label(dash_media,"",14,51,half-28,&fq_font_dejavu_16,Soft);
    for(auto *caption:{dash_title,dash_artist})lv_obj_set_style_text_align(caption,LV_TEXT_ALIGN_CENTER,0);
    const int controls=half*73/100,start=(half-controls)/2,button_w=(controls-12)/3;
    for(int i=0;i<3;++i){
        auto *button=dashboard_button(dash_media,start+i*(button_w+6),top-100,button_w,48,"");
        lv_obj_set_style_bg_color(button,lv_color_hex(i==1?0x525C78:RailOn),0);
        auto *caption=lv_obj_get_child(button,0);
        lv_obj_set_style_text_font(caption,&lv_font_montserrat_24,0);
        lv_obj_set_height(caption,lv_font_get_line_height(&lv_font_montserrat_24));
        lv_label_set_text(caption,i==0?LV_SYMBOL_PREV:i==1?LV_SYMBOL_PLAY:LV_SYMBOL_NEXT);
        if(i==1)dash_play=caption;
        lv_obj_add_event_cb(button,dashboard_media_pressed,LV_EVENT_CLICKED,slot_data(i));dashboard_controls[i+1]=button;
    }
    dash_progress=lv_bar_create(dash_media);lv_obj_set_clickable(dash_progress,false);
    lv_obj_set_pos(dash_progress,13,top-42);lv_obj_set_size(dash_progress,half-26,5);
    lv_bar_set_range(dash_progress,0,1000);
    lv_obj_set_style_bg_color(dash_progress,lv_color_hex(Line),LV_PART_MAIN);
    lv_obj_set_style_bg_color(dash_progress,lv_color_hex(0xB9CAFF),LV_PART_INDICATOR);
    dash_position=label(dash_media,"",13,top-32,half/2-13,&fq_font_dejavu_16,Soft);
    dash_duration=label(dash_media,"",half/2,top-32,half/2-13,&fq_font_dejavu_16,Soft);
    lv_obj_set_style_text_align(dash_duration,LV_TEXT_ALIGN_RIGHT,0);
    for(auto *widget:{dash_progress,dash_position,dash_duration})lv_obj_set_hidden(widget,true);

    dash_timer=dashboard_card(area,0,0,half,top);
    label(dash_timer,"Focus session",16,12,half-32,&fq_font_dejavu_16,Muted);
    dash_countdown=label(dash_timer,"25:00",0,38,half,&lv_font_montserrat_48,Text);
    lv_obj_set_style_text_align(dash_countdown,LV_TEXT_ALIGN_CENTER,0);
    auto *reset=dashboard_button(dash_timer,half/2-105,top-55,98,42,"Reset");
    auto *toggle=dashboard_button(dash_timer,half/2+7,top-55,98,42,"Start");
    dash_timer_toggle=lv_obj_get_child(toggle,0);
    dashboard_controls[9]=reset;dashboard_controls[10]=toggle;
    lv_obj_add_event_cb(reset,[](lv_event_t *){timer_running=false;timer_remaining=1500000;dashboard_poll_at=0;},LV_EVENT_CLICKED,nullptr);
    lv_obj_add_event_cb(toggle,[](lv_event_t *){
        if(timer_running){const int32_t left=static_cast<int32_t>(timer_deadline-millis());timer_remaining=left>0?left:0;}
        else{if(!timer_remaining)timer_remaining=1500000;timer_deadline=millis()+timer_remaining;}
        timer_running=!timer_running;dashboard_poll_at=0;
    },LV_EVENT_CLICKED,nullptr);

    auto *clock=dashboard_card(area,half+gap,0,width-half-gap,top);
    dashboard_clock_card=clock;
    lv_obj_set_clickable(clock,true);
    dash_clock_width=width-half-gap;
    dash_time=label(clock,"--:--",14,13,half-28,&lv_font_montserrat_48,Text);
    dash_date=label(clock,"Clock not set",14,66,half-28,&fq_font_dejavu_16,Muted);
    dash_weather_pill=box(clock,0,0,132,38,19,RailOn);
    dash_weather_icon=label(dash_weather_pill,"",14,7,60,&deck_lucide_60,Soft);
    lv_obj_set_style_transform_scale(dash_weather_icon,102,0);
    lv_obj_set_style_transform_pivot_x(dash_weather_icon,0,0);
    lv_obj_set_style_transform_pivot_y(dash_weather_icon,0,0);
    dash_weather=label(dash_weather_pill,"--",43,7,80,&fq_font_dejavu_bold_20,Text);
    dash_weather_city=label(clock,"Bangalore",dash_clock_width-130,65,116,&fq_font_dejavu_16,Muted);
    dash_clock_stats=clear_box(clock,16,top-65,half-32,57);
    dashboard_build_stats(dash_clock_stats,0,4,half-32,dash_focus_stats);

    const int info_w=width*40/100, middle_y=top+gap;
    dash_output=dashboard_card(area,0,middle_y,info_w,middle);
    dashboard_build_stats(dash_output,0,(middle-62)/2,info_w,dash_stats,true);
    dash_event=dashboard_card(area,0,middle_y,info_w,middle);
    label(dash_event,"Next event",14,11,info_w-28,&fq_font_dejavu_16,Muted);
    dash_event_title=label(dash_event,"Calendar",14,35,info_w-28,&fq_font_dejavu_bold_20,Text);
    dash_event_time=label(dash_event,"",14,62,info_w-28,&fq_font_dejavu_16,Soft);
    const int app_w=(width-info_w-3*gap)/3;
    const char *apps[]={"Discord","Spotify","OBS"};
    for(int i=0;i<3;++i){
        auto *button=dashboard_button(area,info_w+gap+i*(app_w+gap),middle_y,app_w,middle,apps[i]);
        dash_app_labels[i]=lv_obj_get_child(button,0);dashboard_controls[4+i]=button;
        lv_obj_align(dash_app_labels[i],LV_ALIGN_BOTTOM_MID,0,-12);
        dash_app_fallbacks[i]=glyph(button,"lc:e0ff",app_w/2,middle/2-11,27,Soft);
        dash_app_images[i].widget=lv_image_create(button);
        lv_obj_set_size(dash_app_images[i].widget,42,42);
        lv_obj_align(dash_app_images[i].widget,LV_ALIGN_CENTER,0,-12);
        lv_image_set_inner_align(dash_app_images[i].widget,LV_IMAGE_ALIGN_CONTAIN);
        lv_obj_set_clickable(dash_app_images[i].widget,false);
        lv_obj_set_hidden(dash_app_images[i].widget,true);
        lv_obj_add_event_cb(button,[](lv_event_t *event){
            if(!deck_model_host_linked(HostTimeoutMs))return;
            char line[60];snprintf(line,sizeof(line),"{\"type\":\"dashboard-app\",\"slot\":%d}",slot_of(event));deck_model_queue_line(line);
        },LV_EVENT_CLICKED,slot_data(i));
    }

    const int y=middle_y+middle+gap,action_w=width*16/100,volume_w=width*42/100;
    auto *snip=dashboard_button(area,0,y,action_w,bottom,"Snip");
    lv_obj_add_event_cb(snip,dashboard_quick_pressed,LV_EVENT_CLICKED,slot_data(0));
    auto *volume=dashboard_card(area,action_w+gap,y,volume_w,bottom);
    auto *mixer=dashboard_button(volume,12,7,96,30,"");
    lv_obj_set_style_bg_color(mixer,lv_color_hex(RailOn),0);
    glyph(mixer,"lc:e1ab",18,15,20,Soft);
    label(mixer,"Mixer",34,5,58,&fq_font_dejavu_16,Text);
    lv_obj_add_event_cb(mixer,[](lv_event_t *){set_view(ViewMixer);deck_model_queue_line("{\"type\":\"view\",\"v\":2}");},LV_EVENT_CLICKED,nullptr);
    dash_volume_value=label(volume,"--",volume_w/2,9,volume_w/2-12,&fq_font_dejavu_bold_20,Text);
    lv_obj_set_style_text_align(dash_volume_value,LV_TEXT_ALIGN_RIGHT,0);
    dash_volume=material_slider(volume,volume_w,0xB9BCFF,0x404347);dashboard_controls[0]=dash_volume;
    lv_obj_set_pos(dash_volume,12,43);
    lv_obj_set_size(dash_volume,volume_w-24,24);
    lv_obj_set_style_transform_width(dash_volume,-5,LV_PART_KNOB);
    lv_obj_set_style_transform_height(dash_volume,4,LV_PART_KNOB);
    lv_obj_set_ext_click_area(dash_volume,10);
    for(auto code:{LV_EVENT_VALUE_CHANGED,LV_EVENT_RELEASED})lv_obj_add_event_cb(dash_volume,dashboard_volume_changed,code,nullptr);
    dash_output_menu=lv_dropdown_create(volume);
    lv_obj_set_pos(dash_output_menu,12,bottom-58);lv_obj_set_size(dash_output_menu,volume_w-24,48);
    lv_obj_set_style_bg_color(dash_output_menu,lv_color_hex(Bg),0);
    lv_obj_set_style_text_color(dash_output_menu,lv_color_hex(Text),0);
    lv_obj_set_style_border_color(dash_output_menu,lv_color_hex(Line),0);
    lv_obj_set_style_text_font(dash_output_menu,&fq_font_dejavu_16,0);
    auto *list=lv_dropdown_get_list(dash_output_menu);
    lv_obj_set_style_bg_color(list,lv_color_hex(Card),0);
    lv_obj_set_style_text_color(list,lv_color_hex(Text),0);
    lv_obj_set_style_bg_color(list,lv_color_hex(RailOn),LV_PART_SELECTED);
    lv_dropdown_set_symbol(dash_output_menu,"v");
    lv_dropdown_set_text(dash_output_menu," ");
    dash_output_name=label(dash_output_menu,"Unavailable",10,4,volume_w-58,&fq_font_dejavu_16,Text);
    lv_obj_set_height(dash_output_name,2*lv_font_get_line_height(&fq_font_dejavu_16));
    lv_obj_set_clickable(dash_output_name,false);
    lv_obj_align(dash_output_name,LV_ALIGN_LEFT_MID,10,0);
    lv_dropdown_set_options(dash_output_menu,"Unavailable");lv_obj_add_state(dash_output_menu,LV_STATE_DISABLED);
    lv_obj_add_event_cb(dash_output_menu,[](lv_event_t *){
        if(!deck_model_host_linked(HostTimeoutMs)||!dash_output_revision[0])return;
        char line[100];
        snprintf(line,sizeof(line),"{\"type\":\"dashboard-output\",\"index\":%u,\"revision\":\"%s\"}",
            static_cast<unsigned>(lv_dropdown_get_selected(dash_output_menu)),dash_output_revision);
        deck_model_queue_line(line);
    },LV_EVENT_VALUE_CHANGED,nullptr);
    dashboard_controls[8]=dash_output_menu;
    auto *lock=dashboard_button(area,action_w+volume_w+2*gap,y,action_w,bottom,"Lock PC");
    lv_obj_add_event_cb(lock,dashboard_quick_pressed,LV_EVENT_CLICKED,slot_data(2));
    const int shortcuts_x=2*action_w+volume_w+3*gap;
    auto *shortcuts=dashboard_button(area,shortcuts_x,y,width-shortcuts_x,bottom,"Shortcuts");
    lv_obj_add_event_cb(shortcuts,[](lv_event_t *){if(deck_model_host_linked(HostTimeoutMs))deck_model_queue_line("{\"type\":\"nav\",\"do\":\"shortcuts\"}");},LV_EVENT_CLICKED,nullptr);
    for(auto *button:{snip,lock,shortcuts}){
        const int w=button==shortcuts?width-shortcuts_x:action_w;
        const char *icon=button==snip?"lc:e14e":button==lock?"lc:e10b":"lc:e0ff";
        glyph(button,icon,w/2,bottom/2-14,30,Soft);
        lv_obj_align(lv_obj_get_child(button,0),LV_ALIGN_CENTER,0,23);
    }
    dashboard_controls[7]=snip;dashboard_controls[11]=shortcuts;
    dashboard_set_focus(false);
    apply_dashboard_theme();
}

void update_dashboard() {
    if(!dash_time||static_cast<int32_t>(millis()-dashboard_poll_at)<0)return;
    dashboard_poll_at=millis()+250;
    dashboard_text(dash_time,time_service_time_text());dashboard_text(dash_date,time_service_date_text());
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
    if(!dash_art.image){
        lv_obj_set_y(dash_title,49);lv_obj_set_y(dash_artist,75);
    }else{
        lv_obj_set_y(dash_title,24);lv_obj_set_y(dash_artist,51);
    }
    dashboard_text(dash_title,data.title[0]?data.title:"No media playing");dashboard_text(dash_artist,data.artist);
    dashboard_text(dash_play,data.playing?LV_SYMBOL_PAUSE:LV_SYMBOL_PLAY);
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
    deck_stat_t stats[DECK_STATS_MAX]{};const int count=deck_model_stats(stats,DECK_STATS_MAX);
    const char *names[]={"CPU load","RAM","GPU temp"};
    for(int i=0;i<3;++i){
        snprintf(text,sizeof(text),"--");
        for(int j=0;j<count;++j)if(!strcmp(stats[j].name,names[i])){
            snprintf(text,sizeof(text),"%s%s",stats[j].value,stats[j].unit);break;
        }
        if(i==2&&linked&&data.gpu_temp[0])snprintf(text,sizeof(text),"%s%s",data.gpu_temp,strcmp(data.gpu_temp,"--")?"°C":"");
        dashboard_text(dash_stats[i],text);dashboard_text(dash_focus_stats[i],text);
    }
    const bool outputs=linked&&data.output_names[0]&&data.output_revision[0];
    if(!lv_dropdown_is_open(dash_output_menu)){
        const char *options=outputs?data.output_names:"Unavailable";
        if(strcmp(options,dash_output_names)){
            lv_dropdown_set_options(dash_output_menu,options);
            snprintf(dash_output_names,sizeof(dash_output_names),"%s",options);
        }
        lv_dropdown_set_selected(dash_output_menu,outputs?data.output_selected:0);
        char selected_output[100];
        lv_dropdown_get_selected_str(dash_output_menu,selected_output,sizeof(selected_output));
        dashboard_text(dash_output_name,selected_output);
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
    dashboard_text(dash_event_title,linked&&data.event[0]?data.event:"Calendar unavailable");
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
