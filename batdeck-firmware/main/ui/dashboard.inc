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
lv_obj_t *vdate=nullptr,*vartist=nullptr,*vstats[3]{},*vbars[3]{},*vunits[3]{},*vlaunch=nullptr;
lv_obj_t *vonline=nullptr,*vonline_dot=nullptr,*vplay=nullptr,*vart=nullptr,*voutput_name=nullptr;
lv_obj_t *vapp_icons[3]{},*vapp_lines[3]{},*vapp_bg[3]{},*vapp_arrow[3]{};
MediaSeek vseek;
lv_obj_t *vseek_glint=nullptr;
struct VColor {lv_obj_t *o;lv_style_prop_t prop;uint32_t KeyTheme::*color;lv_style_selector_t part;};
VColor vcolors[120]{};int vcolor_count=0;
struct VIcon{lv_obj_t *o;uint32_t KeyTheme::*color;};
VIcon vicons[30]{};int vicon_count=0;
void vcolor(lv_obj_t *o,lv_style_prop_t prop,uint32_t KeyTheme::*color,lv_style_selector_t part=0){
    set_color(o,prop,current_theme().*color,part);
    if(vcolor_count<120)vcolors[vcolor_count++]={o,prop,color,part};
}
lv_obj_t *vlabel(lv_obj_t *p,const char *txt,int x,int y,int w,const lv_font_t *font,uint32_t KeyTheme::*color=&KeyTheme::text){
    auto *o=label(p,txt,x,y,w,font,current_theme().*color);vcolor(o,LV_STYLE_TEXT_COLOR,color);return o;
}
lv_obj_t *vbox(lv_obj_t *p,int x,int y,int w,int h,int radius,uint32_t KeyTheme::*color,bool border=false){
    auto *o=box(p,x,y,w,h,radius,current_theme().*color);vcolor(o,LV_STYLE_BG_COLOR,color);
    if(border){cc_border(o,current_theme().outline,radius);vcolor(o,LV_STYLE_BORDER_COLOR,&KeyTheme::outline);}return o;
}
lv_obj_t *vimg(lv_obj_t *parent,const lv_image_dsc_t *d,int x,int y,uint32_t KeyTheme::*color=&KeyTheme::accent){
    auto *o=lv_image_create(parent);lv_image_set_src(o,d);lv_obj_set_pos(o,x,y);lv_obj_set_size(o,d->header.w,d->header.h);
    lv_obj_set_clickable(o,false);if(vicon_count<30)vicons[vicon_count++]={o,color};return o;
}
lv_obj_t *vbutton(lv_obj_t *p,int x,int y,int w,int h,const char *txt,uint32_t KeyTheme::*bg,uint32_t KeyTheme::*ink,bool border=false){
    auto *o=cc_button(p,x,y,w,h,txt,current_theme().*bg,current_theme().*ink,border);vcolor(o,LV_STYLE_BG_COLOR,bg);vcolor(lv_obj_get_child(o,0),LV_STYLE_TEXT_COLOR,ink);
    if(border)vcolor(o,LV_STYLE_BORDER_COLOR,&KeyTheme::outline);
    return o;
}
void vertical_compact_build();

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
    if(command_screen()&&vdate){
        dashboard_focus=focus;
        lv_obj_set_hidden(dash_media,focus);lv_obj_set_hidden(dash_timer,!focus);lv_obj_set_hidden(dash_event,!focus);
        lv_obj_set_y(vlaunch,focus?163:106);
        for(int i=0;i<3;++i){
            const int y=focus?180+i*69:123+i*88,h=focus?68:87;
            auto *b=dashboard_controls[4+i];lv_obj_set_y(b,y);lv_obj_set_height(b,h);
            lv_obj_set_y(vapp_bg[i],(h-40)/2);lv_obj_set_y(dash_app_labels[i],(h-lv_font_get_line_height(&cc_b17))/2);
            lv_obj_set_y(vapp_icons[i],(h-22)/2);lv_obj_set_y(dash_app_images[i].widget,(h-32)/2);lv_obj_set_y(vapp_arrow[i],(h-18)/2);
            lv_obj_set_y(vapp_lines[i],h-1);
        }
        refresh_command_rail();return;
    }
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
    if(command_screen()&&vdate){
        set_color(root,LV_STYLE_BG_COLOR,theme.background);
        for(int i=0;i<vcolor_count;++i)set_color(vcolors[i].o,vcolors[i].prop,theme.*vcolors[i].color,vcolors[i].part);
        for(int i=0;i<vicon_count;++i){
            lv_obj_set_style_image_recolor(vicons[i].o,lv_color_hex(theme.*vicons[i].color),0);
            lv_obj_set_style_image_recolor_opa(vicons[i].o,key_theme==KeyThemeLime?LV_OPA_TRANSP:LV_OPA_COVER,0);
        }
        lv_obj_set_style_image_recolor(vart,lv_color_hex(theme.accent),0);
        lv_obj_set_style_image_recolor_opa(vart,key_theme==KeyThemeLime?LV_OPA_TRANSP:LV_OPA_COVER,0);
        lv_obj_set_style_text_color(dash_output_menu,lv_color_hex(theme.text),0);
        auto *list=lv_dropdown_get_list(dash_output_menu);set_color(list,LV_STYLE_BG_COLOR,theme.tile);set_color(list,LV_STYLE_BG_COLOR,theme.pressed,LV_PART_SELECTED);set_color(list,LV_STYLE_TEXT_COLOR,theme.text);
        lv_obj_set_style_bg_color(dash_volume,lv_color_hex(theme.text),LV_PART_KNOB);
        refresh_command_rail();return;
    }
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
    if(command_screen()){vertical_compact_build();return;}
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

void vertical_compact_build(){
    auto *root=views[ViewDashboard];const auto &t=current_theme();lv_obj_set_gesture_bubble(root,false);
    lv_obj_set_style_bg_opa(root,LV_OPA_COVER,0);set_color(root,LV_STYLE_BG_COLOR,t.background);
    constexpr int width=725,left=10,media_w=386,right=406,right_w=309,main_y=34,main_h=352;
    auto *area=clear_box(root,0,0,width,480);auto *clock=dashboard_clock_card=clear_box(area,left,3,width-20,24);
    dash_time=vlabel(clock,"--:--",0,2,67,&cc_b17);
    vdate=vlabel(clock,"",72,6,110,&cc_b11);
    dash_weather_pill=clear_box(clock,184,4,115,18);
    dash_weather_icon=label(dash_weather_pill,"",0,0,60,&deck_lucide_60,t.accent);vcolor(dash_weather_icon,LV_STYLE_TEXT_COLOR,&KeyTheme::accent);
    lv_obj_set_style_transform_pivot_x(dash_weather_icon,0,0);lv_obj_set_style_transform_pivot_y(dash_weather_icon,0,0);lv_obj_set_style_transform_scale(dash_weather_icon,64,0);
    dash_weather=vlabel(dash_weather_pill,"--",20,1,75,&cc_r12);vonline_dot=vbox(clock,width-115,9,7,7,4,&KeyTheme::accent);
    vonline=vlabel(clock,"PC ONLINE",width-102,6,90,&cc_r11,&KeyTheme::accent);
    vbox(area,left,28,width-20,1,0,&KeyTheme::outline);
    dash_media=vbox(area,left,main_y,media_w,main_h,12,&KeyTheme::tile,true);
    vbox(dash_media,15,36,140,140,9,&KeyTheme::pressed,true);
    vart=lv_image_create(dash_media);lv_image_set_src(vart,&cc_img_art);lv_obj_set_pos(vart,16,37);lv_obj_set_size(vart,138,138);lv_image_set_inner_align(vart,LV_IMAGE_ALIGN_COVER);lv_obj_set_clickable(vart,false);
    auto *art_inset=clear_box(dash_media,16,37,138,138);lv_obj_set_style_radius(art_inset,7,0);lv_obj_set_style_clip_corner(art_inset,true,0);
    dash_art.widget=lv_image_create(art_inset);lv_obj_set_pos(dash_art.widget,0,0);lv_obj_set_size(dash_art.widget,138,138);
    lv_image_set_inner_align(dash_art.widget,LV_IMAGE_ALIGN_COVER);lv_obj_set_clickable(dash_art.widget,false);lv_obj_set_hidden(dash_art.widget,true);
    dash_placeholder=vart;dash_title=vlabel(dash_media,"No media playing",169,43,media_w-184,&cc_b24);
    lv_obj_set_height(dash_title,2*lv_font_get_line_height(&cc_b24)+3);
    vartist=vlabel(dash_media,"",169,115,media_w-184,&cc_r15);
    vlabel(dash_media,"MEDIA SESSION",169,144,media_w-184,&cc_b11,&KeyTheme::text);
    dash_progress=lv_bar_create(dash_media);lv_obj_set_pos(dash_progress,15,215);lv_obj_set_size(dash_progress,media_w-30,10);lv_bar_set_range(dash_progress,0,10000);
    vseek_glint=media_seek_glint(dash_media,15,216);
    vcolor(dash_progress,LV_STYLE_BG_COLOR,&KeyTheme::outline,LV_PART_MAIN);vcolor(dash_progress,LV_STYLE_BG_COLOR,&KeyTheme::accent,LV_PART_INDICATOR);lv_obj_set_clickable(dash_progress,false);
    lv_obj_set_style_bg_opa(dash_progress,LV_OPA_COVER,LV_PART_MAIN);lv_obj_set_style_bg_opa(dash_progress,LV_OPA_COVER,LV_PART_INDICATOR);
    dash_position=vlabel(dash_media,"",15,231,85,&cc_r12);dash_duration=vlabel(dash_media,"",media_w-100,231,85,&cc_r12);lv_obj_set_style_text_align(dash_duration,LV_TEXT_ALIGN_RIGHT,0);
    const int bw=(media_w-50)/3;const lv_image_dsc_t *images[]={&cc_img_prev,&cc_img_play,&cc_img_next};
    for(int i=0;i<3;++i){
        auto *b=dashboard_controls[i+1]=vbutton(dash_media,15+i*(bw+10),256,bw,76,"",i==1?&KeyTheme::accent:&KeyTheme::pressed,i==1?&KeyTheme::background:&KeyTheme::text);
        auto *im=vimg(b,images[i],(bw-images[i]->header.w)/2,(76-images[i]->header.h)/2,i==1?&KeyTheme::background:&KeyTheme::accent);
        if(i==1){vplay=im;dash_play=lv_obj_get_child(b,0);}
        lv_obj_add_event_cb(b,dashboard_media_pressed,LV_EVENT_CLICKED,slot_data(i));
    }
    dash_timer=vbox(area,left,main_y,media_w,main_h,11,&KeyTheme::accent);
    vlabel(dash_timer,"FOCUS SESSION / POMODORO",18,16,media_w-36,&cc_b11,&KeyTheme::background);
    dash_countdown=vlabel(dash_timer,"25:00",18,100,media_w-36,&cc_mono73,&KeyTheme::background);lv_obj_set_style_text_letter_space(dash_countdown,-4,0);
    vlabel(dash_timer,"Ready for a focused session",18,167,media_w-36,&cc_r15,&KeyTheme::background);
    const int timer_w=(media_w-46)/2;
    auto *reset=dashboard_controls[9]=vbutton(dash_timer,18,256,timer_w,76,"Reset",&KeyTheme::accent,&KeyTheme::background,true);
    auto *toggle=dashboard_controls[10]=vbutton(dash_timer,28+timer_w,256,timer_w,76,"Start",&KeyTheme::background,&KeyTheme::accent);
    dash_timer_toggle=lv_obj_get_child(toggle,0);
    lv_obj_add_event_cb(reset,[](lv_event_t *){timer_running=false;timer_remaining=1500000;dashboard_poll_at=0;},LV_EVENT_CLICKED,nullptr);
    lv_obj_add_event_cb(toggle,[](lv_event_t *){
        if(timer_running){const int32_t left=static_cast<int32_t>(timer_deadline-millis());timer_remaining=left>0?left:0;}
        else{if(!timer_remaining)timer_remaining=1500000;timer_deadline=millis()+timer_remaining;}timer_running=!timer_running;dashboard_poll_at=0;
    },LV_EVENT_CLICKED,nullptr);
    auto *stats=vbox(area,right,main_y,right_w,66,7,&KeyTheme::tile);
    vbox(stats,0,0,3,66,0,&KeyTheme::accent);
    const char *names[]={"CPU","RAM","GPU"};
    for(int i=0;i<3;++i){
        int x=13+i*95;vlabel(stats,names[i],x,7,85,&cc_b11);
        vstats[i]=vlabel(stats,"--",x,22,85,&cc_b24);vunits[i]=vlabel(stats,"",x+32,35,45,&cc_b12);
        vbars[i]=lv_bar_create(stats);lv_obj_set_pos(vbars[i],x,57);lv_obj_set_size(vbars[i],86,3);lv_bar_set_range(vbars[i],0,100);
        vcolor(vbars[i],LV_STYLE_BG_COLOR,&KeyTheme::outline,LV_PART_MAIN);vcolor(vbars[i],LV_STYLE_BG_COLOR,&KeyTheme::accent,LV_PART_INDICATOR);
        lv_obj_set_style_bg_opa(vbars[i],LV_OPA_COVER,LV_PART_MAIN);lv_obj_set_style_bg_opa(vbars[i],LV_OPA_COVER,LV_PART_INDICATOR);lv_obj_set_clickable(vbars[i],false);
    }
    dash_event=clear_box(area,right,105,right_w,52);vimg(dash_event,&cc_img_calendar,6,10);
    dash_event_title=vlabel(dash_event,"Next event",42,7,right_w-54,&cc_b15);
    dash_event_time=vlabel(dash_event,"No upcoming event",42,30,right_w-54,&cc_r12);
    vbox(dash_event,0,51,right_w,1,0,&KeyTheme::outline);
    vlaunch=vlabel(area,"QUICK LAUNCH",right,106,right_w,&cc_b11);
    const char *apps[]={"Helium","Discord","Steam"};const lv_image_dsc_t *assets[]={&cc_img_helium,&cc_img_discord,&cc_img_steam};
    for(int i=0;i<3;++i){
        auto *b=dashboard_controls[4+i]=lv_button_create(area);flat(b,t.background);lv_obj_set_size(b,right_w,87);lv_obj_set_pos(b,right,123+i*88);vcolor(b,LV_STYLE_BG_COLOR,&KeyTheme::background);
        lv_obj_set_style_bg_color(b,lv_color_hex(t.pressed),LV_STATE_PRESSED);
        vapp_bg[i]=vbox(b,6,23,40,40,8,&KeyTheme::pressed);
        vapp_icons[i]=vimg(b,assets[i],15,32);dash_app_labels[i]=vlabel(b,apps[i],58,34,right_w-90,&cc_b17);
        vapp_arrow[i]=vimg(b,&cc_img_arrow,right_w-23,34,&KeyTheme::text);
        vapp_lines[i]=vbox(b,0,86,right_w,1,0,&KeyTheme::outline);
        dash_app_images[i].widget=lv_image_create(b);lv_obj_set_pos(dash_app_images[i].widget,10,27);lv_obj_set_size(dash_app_images[i].widget,32,32);
        lv_image_set_inner_align(dash_app_images[i].widget,LV_IMAGE_ALIGN_CONTAIN);lv_obj_set_clickable(dash_app_images[i].widget,false);lv_obj_set_hidden(dash_app_images[i].widget,true);
        dash_app_fallbacks[i]=vapp_icons[i];
        lv_obj_add_event_cb(b,[](lv_event_t *event){
            if(!deck_model_host_linked(HostTimeoutMs)||deck_model_locked())return;
            char line[60];snprintf(line,sizeof(line),"{\"type\":\"dashboard-app\",\"slot\":%d}",slot_of(event));deck_model_queue_line(line);
        },LV_EVENT_CLICKED,slot_data(i));
    }
    auto *dock=vbox(area,left,394,width-20,78,11,&KeyTheme::tile,true);
    constexpr int dock_volume=342,action1=100,action2=112,action3=141;
    auto *mixer=vbutton(dock,8,4,88,24,"Mixer",&KeyTheme::tile,&KeyTheme::accent);
    lv_obj_add_event_cb(mixer,[](lv_event_t *){set_view(ViewMixer);deck_model_queue_line("{\"type\":\"view\",\"v\":2}");},LV_EVENT_CLICKED,nullptr);
    dash_volume_value=vlabel(dock,"--",218,9,110,&cc_b12);lv_obj_set_style_text_align(dash_volume_value,LV_TEXT_ALIGN_RIGHT,0);
    dash_volume=material_slider(dock,dock_volume,t.accent,t.outline);lv_obj_set_pos(dash_volume,14,35);lv_obj_set_size(dash_volume,dock_volume-28,12);
    lv_obj_set_style_bg_opa(dash_volume,LV_OPA_COVER,LV_PART_KNOB);lv_obj_set_style_opa(dash_volume,LV_OPA_COVER,LV_PART_KNOB);
    lv_obj_set_style_pad_all(dash_volume,3,LV_PART_KNOB);lv_obj_set_style_radius(dash_volume,3,LV_PART_KNOB);
    vcolor(dash_volume,LV_STYLE_BG_COLOR,&KeyTheme::outline,LV_PART_MAIN);vcolor(dash_volume,LV_STYLE_BG_COLOR,&KeyTheme::accent,LV_PART_INDICATOR);
    dashboard_controls[0]=dash_volume;
    for(auto code:{LV_EVENT_VALUE_CHANGED,LV_EVENT_RELEASED})lv_obj_add_event_cb(dash_volume,dashboard_volume_changed,code,nullptr);
    dash_output_menu=lv_dropdown_create(dock);lv_obj_set_pos(dash_output_menu,8,53);lv_obj_set_size(dash_output_menu,dock_volume-16,22);
    lv_obj_set_style_bg_opa(dash_output_menu,LV_OPA_TRANSP,0);lv_obj_set_style_border_width(dash_output_menu,0,0);lv_obj_set_style_pad_all(dash_output_menu,3,0);lv_obj_set_style_text_font(dash_output_menu,&cc_r11,0);
    lv_dropdown_set_symbol(dash_output_menu,"");lv_dropdown_set_text(dash_output_menu," ");
    voutput_name=vlabel(dash_output_menu,"Unavailable",3,1,dock_volume-24,&cc_r11);
    lv_obj_set_clickable(voutput_name,false);lv_dropdown_set_options(dash_output_menu,"Unavailable");lv_obj_add_state(dash_output_menu,LV_STATE_DISABLED);dashboard_controls[8]=dash_output_menu;
    lv_obj_add_event_cb(dash_output_menu,[](lv_event_t *){
        if(!deck_model_host_linked(HostTimeoutMs)||!dash_output_revision[0])return;
        char line[100];snprintf(line,sizeof(line),"{\"type\":\"dashboard-output\",\"index\":%u,\"revision\":\"%s\"}",static_cast<unsigned>(lv_dropdown_get_selected(dash_output_menu)),dash_output_revision);deck_model_queue_line(line);
    },LV_EVENT_VALUE_CHANGED,nullptr);
    const int xs[]={dock_volume,dock_volume+action1,dock_volume+action1+action2},ws[]={action1,action2,action3};
    const char *names2[]={"Snip","Lock PC","Shortcuts"};const lv_image_dsc_t *icons[]={&cc_img_snip,&cc_img_lock,&cc_img_keys};
    for(int i=0;i<3;++i){
        auto *b=vbutton(dock,xs[i],0,ws[i],78,names2[i],i==2?&KeyTheme::accent:&KeyTheme::tile,i==2?&KeyTheme::background:&KeyTheme::text);
        lv_obj_set_style_radius(b,8,0);auto *caption=lv_obj_get_child(b,0);lv_obj_set_style_text_font(caption,&cc_b13,0);
        lv_obj_set_width(caption,ws[i]-31);lv_obj_set_align(caption,LV_ALIGN_TOP_LEFT);lv_obj_set_x(caption,27);lv_obj_set_y(caption,31);lv_obj_set_style_text_align(caption,LV_TEXT_ALIGN_CENTER,0);
        vimg(b,icons[i],8,28,i==2?&KeyTheme::background:&KeyTheme::accent);
        if(i<2)vbox(b,0,0,1,78,0,&KeyTheme::outline);
        lv_obj_add_event_cb(b,[](lv_event_t *event){
            if(deck_model_locked()||!deck_model_host_linked(HostTimeoutMs))return;
            const int i=slot_of(event);
            deck_model_queue_line(i==0?"{\"type\":\"dashboard-quick\",\"do\":\"screenshot\"}":i==1?"{\"type\":\"dashboard-quick\",\"do\":\"lock\"}":"{\"type\":\"nav\",\"do\":\"shortcuts\"}");
        },LV_EVENT_CLICKED,slot_data(i));
        if(i==0)dashboard_controls[7]=b;
        if(i==2)dashboard_controls[11]=b;
    }
    dashboard_set_focus(false);apply_dashboard_theme();
}

void update_dashboard() {
    if(!dash_time)return;
    if(static_cast<int32_t>(millis()-dashboard_poll_at)<0){paint_media_seek(vseek,dash_progress,dash_position,vseek_glint,dash_output_menu);return;}
    dashboard_poll_at=millis()+250;
    dashboard_text(dash_time,time_service_time_text());
    deck_dashboard_t data{};deck_model_dashboard(&data);
    const bool linked=deck_model_host_linked(HostTimeoutMs);
    if(vdate){
        dashboard_text(vdate,time_service_date_text());dashboard_text(vartist,linked?data.artist:"");
        dashboard_text(vonline,linked?"PC ONLINE":"PC OFFLINE");
        set_color(vonline,LV_STYLE_TEXT_COLOR,linked?current_theme().accent:view_muted());set_color(vonline_dot,LV_STYLE_BG_COLOR,linked?current_theme().accent:view_muted());
        deck_stat_t list[DECK_STATS_MAX]{};const int count=deck_model_stats(list,DECK_STATS_MAX);const char *names[]={"CPU load","RAM","GPU temp"};
        for(int i=0;i<3;++i){
            char val[24]="--",unit[12]="";int percent=0;
            for(int j=0;j<count;++j)if(linked&&!strcmp(list[j].name,names[i])){snprintf(val,sizeof(val),"%s",list[j].value);snprintf(unit,sizeof(unit),"%s",list[j].unit);percent=list[j].percent;break;}
            if(i==2&&linked&&data.gpu_temp[0]){snprintf(val,sizeof(val),"%s",data.gpu_temp);snprintf(unit,sizeof(unit),"%s",strcmp(val,"--")?"\xC2\xB0""C":"");sscanf(val,"%d",&percent);}
            dashboard_text(vstats[i],val);dashboard_text(vunits[i],unit);media_stat_unit(vstats[i],vunits[i],13+i*95,86,val);
            lv_bar_set_value(vbars[i],LV_CLAMP(0,percent,100),LV_ANIM_OFF);
        }
    }
    if(!linked){data.title[0]=data.artist[0]=data.artwork[0]='\0';data.duration=0;data.playing=false;data.volume=-1;}
    if(vseek_glint)vseek.sample(data,millis());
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
        if(!vseek_glint)lv_bar_set_value(dash_progress,data.position*1000/data.duration,LV_ANIM_OFF);
        char elapsed[16],total[16];
        snprintf(elapsed,sizeof(elapsed),"%d:%02d",data.position/60,data.position%60);
        snprintf(total,sizeof(total),"%d:%02d",data.duration/60,data.duration%60);
        if(!vseek_glint)dashboard_text(dash_position,elapsed);
        dashboard_text(dash_duration,total);
    }
    paint_media_seek(vseek,dash_progress,dash_position,vseek_glint,dash_output_menu);
    dashboard_text(dash_title,data.title[0]?data.title:"No media playing");
    char transport_glyph[5]{};
    if(vplay){const auto *asset=data.playing?&cc_img_pause:&cc_img_play;if(lv_image_get_src(vplay)!=asset)lv_image_set_src(vplay,asset);}
    else if(deck_lucide_glyph(data.playing?"lc:e12e":"lc:e13c",transport_glyph))dashboard_text(dash_play,transport_glyph);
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
        if(voutput_name){char output[96]{};lv_dropdown_get_selected_str(dash_output_menu,output,sizeof(output));dashboard_text(voutput_name,output);}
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
    if(vdate){
        const char *known[]={"Helium","Discord","Steam"};const lv_image_dsc_t *assets[]={&cc_img_helium,&cc_img_discord,&cc_img_steam};
        for(int i=0;i<3;++i){
            bool match=false;for(int j=0;j<3;++j)if(!strcmp(data.apps[i],known[j])){if(lv_image_get_src(vapp_icons[i])!=assets[j])lv_image_set_src(vapp_icons[i],assets[j]);match=true;break;}
            if(!match)lv_image_set_src(vapp_icons[i],&cc_img_keys);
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
