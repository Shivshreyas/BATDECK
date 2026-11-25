/* Dashboard widgets share the UI task and existing model/host protocols. */
lv_obj_t *dash_time=nullptr,*dash_date=nullptr,*dash_title=nullptr,*dash_artist=nullptr,*dash_play=nullptr;
lv_obj_t *dash_stats[4]{},*dash_weather=nullptr,*dash_weather_icon=nullptr,*dash_volume=nullptr,*dash_volume_value=nullptr;
ImageTile dash_art;
lv_obj_t *dash_placeholder=nullptr,*dash_progress=nullptr,*dash_position=nullptr,*dash_duration=nullptr;
char dash_art_id[16]{};
uint32_t dash_art_generation=0,dash_art_retry=0;
uint32_t dashboard_poll_at=0,dashboard_volume_hold=0,dashboard_volume_sent=0;

void dashboard_text(lv_obj_t *object,const char *text) {
    if(object&&strcmp(lv_label_get_text(object),text))lv_label_set_text(object,text);
}

lv_obj_t *dashboard_card(lv_obj_t *area,int x,int y,int w,int h,uint32_t color=Card) {
    return box(area,x,y,w,h,18,color);
}

lv_obj_t *material_slider(lv_obj_t *parent,int width,uint32_t color,uint32_t track) {
    auto *slider=lv_slider_create(parent);lv_obj_set_pos(slider,16,76);lv_obj_set_size(slider,width-32,28);
    lv_slider_set_range(slider,0,100);
    lv_obj_set_style_radius(slider,14,LV_PART_MAIN);lv_obj_set_style_bg_color(slider,lv_color_hex(track),LV_PART_MAIN);
    lv_obj_set_style_bg_opa(slider,LV_OPA_COVER,LV_PART_MAIN);
    lv_obj_set_style_bg_color(slider,lv_color_hex(color),LV_PART_INDICATOR);lv_obj_set_style_radius(slider,14,LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(slider,lv_color_hex(color),LV_PART_KNOB);lv_obj_set_style_radius(slider,3,LV_PART_KNOB);
    /* LVGL positions slider knobs from track dimensions, not style width. */
    lv_obj_set_style_pad_all(slider,0,LV_PART_KNOB);
    lv_obj_set_style_transform_width(slider,-8,LV_PART_KNOB);lv_obj_set_style_transform_height(slider,5,LV_PART_KNOB);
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

void build_dashboard() {
    auto *root=views[ViewDashboard];lv_obj_set_gesture_bubble(root,false);
    lv_obj_t *summary=nullptr;head(root,"Dashboard",&summary);
    auto *area=clear_box(root,Pad,Top+HeadH,ContentW,H-2*Top-HeadH);
    const int gap=10,height=H-2*Top-HeadH;
    const int row=(height-2*gap)*29/100, bottom_h=height-2*(row+gap);
    const int half=(ContentW-gap)/2,right=ContentW-half-gap;
    const int quick_w=half,volume_w=(ContentW-2*gap)*32/100;
    const int shortcuts_w=ContentW-2*gap-quick_w-volume_w;
    const int media_h=2*row+gap;
    auto *media=dashboard_card(area,0,0,half,media_h,0x303134);
    lv_obj_set_style_clip_corner(media,true,0);
    dash_art.widget=lv_image_create(media);
    lv_obj_set_size(dash_art.widget,half,media_h);
    lv_image_set_inner_align(dash_art.widget,LV_IMAGE_ALIGN_COVER);
    lv_obj_set_clickable(dash_art.widget,false);
    lv_obj_set_hidden(dash_art.widget,true);
    dash_placeholder=label(media,LV_SYMBOL_AUDIO,0,media_h/4-18,half,&lv_font_montserrat_48,Soft);
    lv_obj_set_style_text_align(dash_placeholder,LV_TEXT_ALIGN_CENTER,0);

    auto *caption=box(media,0,media_h-124,half,124,0,0x17181A);
    lv_obj_set_style_bg_opa(caption,LV_OPA_80,0);
    dash_title=label(caption,"No media playing",16,8,half-32,&fq_font_dejavu_bold_20,Text);
    dash_artist=label(caption,"",16,33,half-32,&fq_font_dejavu_16,Soft);
    dash_progress=lv_bar_create(caption);lv_obj_set_clickable(dash_progress,false);
    lv_obj_set_pos(dash_progress,16,51);lv_obj_set_size(dash_progress,half-32,5);
    lv_bar_set_range(dash_progress,0,1000);
    lv_obj_set_style_bg_color(dash_progress,lv_color_hex(Line),LV_PART_MAIN);
    lv_obj_set_style_bg_color(dash_progress,lv_color_hex(Accent),LV_PART_INDICATOR);
    dash_position=label(caption,"",16,58,half/2-16,&fq_font_dejavu_16,Soft);
    dash_duration=label(caption,"",half/2,58,half/2-16,&fq_font_dejavu_16,Soft);
    for(auto *widget:{dash_progress,dash_position,dash_duration})lv_obj_set_hidden(widget,true);
    lv_obj_set_style_text_align(dash_duration,LV_TEXT_ALIGN_RIGHT,0);
    for(int i=0;i<3;++i){auto *button=lv_button_create(caption);flat(button,i==1?0xD3E3FD:0x303134);
        lv_obj_set_pos(button,half/2-78+i*56,80);lv_obj_set_size(button,44,40);lv_obj_set_style_radius(button,20,0);
        auto *text=label(button,i==0?LV_SYMBOL_PREV:i==1?LV_SYMBOL_PLAY:LV_SYMBOL_NEXT,0,0,44,&lv_font_montserrat_20,i==1?0x18304B:Text);
        lv_obj_set_style_text_align(text,LV_TEXT_ALIGN_CENTER,0);lv_obj_center(text);if(i==1)dash_play=text;
        lv_obj_add_event_cb(button,dashboard_media_pressed,LV_EVENT_CLICKED,slot_data(i));dashboard_controls[i+1]=button;
    }
    auto *clock=dashboard_card(area,half+gap,0,right,row);
    const int split=right*2/3;
    dash_time=label(clock,"--:--",16,14,split-20,&lv_font_montserrat_48,Text);
    dash_date=label(clock,"Clock not set",16,row-30,split-20,&fq_font_dejavu_16,Muted);
    box(clock,split,22,1,row-44,0,Line);
    dash_weather_icon=label(clock,"",split+13,32,60,&deck_lucide_60,Soft);
    lv_obj_set_style_transform_scale(dash_weather_icon,112,0);
    lv_obj_set_style_transform_pivot_x(dash_weather_icon,0,0);
    lv_obj_set_style_transform_pivot_y(dash_weather_icon,0,0);
    dash_weather=label(clock,"--",split+42,32,right-split-46,&fq_font_dejavu_bold_20,Text);
    label(clock,"Bangalore",split+13,row-30,right-split-15,&fq_font_dejavu_16,Muted);
    auto *stats=dashboard_card(area,half+gap,row+gap,right,row);
    const char *names[]={"CPU usage","RAM","GPU usage","GPU temp"};
    for(int i=0;i<4;++i){const int cell=right/4;
        auto *name=label(stats,names[i],i*cell,row/2-30,cell,&fq_font_dejavu_16,Muted);lv_obj_set_style_text_align(name,LV_TEXT_ALIGN_CENTER,0);
        dash_stats[i]=label(stats,"--",i*cell,row/2+2,cell,&fq_font_dejavu_bold_20,Text);lv_obj_set_style_text_align(dash_stats[i],LV_TEXT_ALIGN_CENTER,0);
    }
    auto *quick=dashboard_card(area,0,2*(row+gap),quick_w,bottom_h);
    const char *names_quick[]={"Capture","Desktop","Lock PC"};
    const char *icons_quick[]={LV_SYMBOL_IMAGE,LV_SYMBOL_LIST,LV_SYMBOL_CLOSE};
    constexpr int inset=9, button_gap=5, icon_height=24, caption_gap=8;
    const int width=(quick_w-2*inset-2*button_gap)/3;
    const int button_height=bottom_h-2*inset;
    const int icon_top=(button_height-icon_height-caption_gap-lv_font_get_line_height(&fq_font_dejavu_16))/2;
    for(int i=0;i<3;++i){
        auto *button=lv_button_create(quick);flat(button,RailOn);
        lv_obj_set_pos(button,inset+i*(width+button_gap),inset);
        lv_obj_set_size(button,width,button_height);lv_obj_set_style_radius(button,12,0);
        if(i==2)glyph(button,"lc:e10b",width/2,icon_top+icon_height/2,icon_height,Accent);
        else {
            auto *icon=label(button,icons_quick[i],0,icon_top+(icon_height-lv_font_get_line_height(&lv_font_montserrat_24))/2,width,&lv_font_montserrat_24,Cyan);
            lv_obj_set_style_text_align(icon,LV_TEXT_ALIGN_CENTER,0);
        }
        auto *caption=label(button,names_quick[i],0,icon_top+icon_height+caption_gap,width,&fq_font_dejavu_16,Text);
        lv_obj_set_style_text_align(caption,LV_TEXT_ALIGN_CENTER,0);
        dashboard_controls[i+4]=button;
        lv_obj_add_event_cb(button,dashboard_quick_pressed,LV_EVENT_CLICKED,slot_data(i));
    }
    auto *volume=dashboard_card(area,quick_w+gap,2*(row+gap),volume_w,bottom_h);
    label(volume,"Master volume",16,13,volume_w-32,&fq_font_dejavu_bold_20,Text);
    dash_volume_value=label(volume,"--",16,43,volume_w-32,&fq_font_dejavu_16,Purple);
    dash_volume=material_slider(volume,volume_w,Purple,0x473E56);dashboard_controls[0]=dash_volume;
    for(auto code:{LV_EVENT_VALUE_CHANGED,LV_EVENT_RELEASED})lv_obj_add_event_cb(dash_volume,dashboard_volume_changed,code,nullptr);
    auto *shortcuts=lv_button_create(area);flat(shortcuts,0x343F37);lv_obj_set_pos(shortcuts,quick_w+volume_w+2*gap,2*(row+gap));lv_obj_set_size(shortcuts,shortcuts_w,bottom_h);lv_obj_set_style_radius(shortcuts,18,0);
    glyph(shortcuts,"lc:e0ff",shortcuts_w/2,bottom_h/2-16,32,Accent);
    auto *shortcut_label=label(shortcuts,"Shortcuts",0,bottom_h/2+10,shortcuts_w,&fq_font_dejavu_bold_20,Text);lv_obj_set_style_text_align(shortcut_label,LV_TEXT_ALIGN_CENTER,0);
    lv_obj_add_event_cb(shortcuts,[](lv_event_t *){if(deck_model_host_linked(HostTimeoutMs))deck_model_queue_line("{\"type\":\"nav\",\"do\":\"shortcuts\"}");},LV_EVENT_CLICKED,nullptr);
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
    const char *names[]={"CPU load","RAM","GPU load","GPU temp"};
    for(int i=0;i<4;++i){snprintf(text,sizeof(text),"--");for(int j=0;j<count;++j)if(!strcmp(stats[j].name,names[i])){snprintf(text,sizeof(text),"%s%s",stats[j].value,stats[j].unit);break;}const char *gpu=i==2?data.gpu_load:i==3?data.gpu_temp:"";
        if(linked&&gpu[0])snprintf(text,sizeof(text),"%s%s",gpu,strcmp(gpu,"--")?(i==2?"%":"°C"):"");
        dashboard_text(dash_stats[i],text);}
}
