/* Dashboard widgets share the UI task and existing model/host protocols. */
#include "fonts/cc_assets.h"
lv_obj_t *dash_time=nullptr,*dash_date=nullptr,*dash_title=nullptr,*dash_artist=nullptr,*dash_play=nullptr;
lv_obj_t *dash_stats[3]{},*dash_focus_stats[3]{},*dash_weather=nullptr,*dash_weather_icon=nullptr,*dash_volume=nullptr,*dash_volume_value=nullptr;
ImageTile dash_art,dash_app_images[3];
lv_obj_t *dash_app_fallbacks[3]{},*dash_weather_city=nullptr,*dash_weather_pill=nullptr;
char dash_app_icon_ids[3][16]{};
uint32_t dash_app_generation=0;
int dash_clock_width=0;
lv_obj_t *cmd_title=nullptr,*cmd_online=nullptr,*cmd_launch=nullptr,*cmd_subtitle=nullptr,*cmd_online_dot=nullptr,*cmd_play_icon=nullptr,*cmd_weather_asset=nullptr;
lv_obj_t *cmd_stat_units[3]{},*cmd_statbars[3]{},*cmd_app_bg[3]{},*cmd_app_bitmap[3]{},*cmd_app_arrow[3]{},*cmd_app_line[3]{};
lv_obj_t *cmd_event_label=nullptr,*cmd_event_sub=nullptr,*cmd_artfallback=nullptr;
MediaSeek cmd_seek;
lv_obj_t *cmd_seek_glint=nullptr;
// Keep the approved Lime colors exact, and map decorative surfaces and
// glyphs to the selected palette instead of mixing fixed lime with other themes.
struct CommandColorRef {lv_obj_t *obj;lv_style_prop_t prop;lv_style_selector_t selector;uint32_t color;};
CommandColorRef cmd_colors[128]{};
size_t cmd_color_count=0;
struct CommandIconRef {lv_obj_t *obj;uint32_t color;};
CommandIconRef cmd_icons[20]{};
size_t cmd_icon_count=0;
uint32_t cmd_theme_hex(uint32_t original) {
    if(key_theme==KeyThemeLime)return original;
    const auto &t=KeyThemes[key_theme];
    switch(original){
        case Accent:return t.accent;
        case Text:case 0xEAF2E9:case 0xF4F7ED:return t.text;
        case Soft:case 0xC7D9C0:return lv_color_to_u32(lv_color_mix(lv_color_hex(t.text),lv_color_hex(t.background),220))&0xFFFFFF;
        case Muted:case 0xB4C0B7:case 0xB5C2BB:case 0xAEBBB1:
            return lv_color_to_u32(lv_color_mix(lv_color_hex(t.text),lv_color_hex(t.background),170))&0xFFFFFF;
        case 0x17251A:case 0x19251B:case 0x152119:case 0x445A37:case 0x435738:case 0x334C30:case 0x14231A:return t.background;
        case 0x2B4136:case 0x24342B:return t.pressed;
        case 0x202B29:return t.tile;
        case Line:case 0x34433C:case 0x59705D:case 0x35413D:case 0x3D4B42:case 0x33443B:case 0x394B40:case 0x33413C:case 0x405047:return t.outline;
        default:return original;
    }
}
void cmd_theme_color(lv_obj_t *o,lv_style_prop_t prop,uint32_t c,lv_style_selector_t selector=0){
    bool known=false;
    for(size_t i=0;i<cmd_color_count;++i)if(cmd_colors[i].obj==o&&cmd_colors[i].prop==prop&&cmd_colors[i].selector==selector){
        cmd_colors[i].color=c;known=true;break;
    }
    if(!known&&cmd_color_count<sizeof(cmd_colors)/sizeof(cmd_colors[0]))cmd_colors[cmd_color_count++]={o,prop,selector,c};
    set_color(o,prop,cmd_theme_hex(c),selector);
}
lv_obj_t *cmd_box(lv_obj_t *p,int x,int y,int w,int h,int radius,uint32_t c){
    auto *o=box(p,x,y,w,h,radius,c);cmd_theme_color(o,LV_STYLE_BG_COLOR,c);return o;
}
lv_obj_t *cmd_text(lv_obj_t *p,const char *text,int x,int y,int w,const lv_font_t *font,uint32_t c){
    auto *o=label(p,text,x,y,w,font,c);cmd_theme_color(o,LV_STYLE_TEXT_COLOR,c);return o;
}
lv_obj_t *cmd_icon(lv_obj_t *p,const lv_image_dsc_t *d,int x,int y){
    auto *i=lv_image_create(p);lv_image_set_src(i,d);lv_obj_set_pos(i,x,y);lv_obj_set_size(i,d->header.w,d->header.h);lv_obj_set_clickable(i,false);
    // Brand logos and real artwork retain their intrinsic colors. All UI glyphs
    // and the transparent record-art fallback follow the active palette.
    if(d!=&cc_img_helium&&d!=&cc_img_discord&&d!=&cc_img_steam){
        uint32_t c=d==&cc_img_play||d==&cc_img_pause||d==&cc_img_keys?0x14231A:d==&cc_img_arrow?Muted:d==&cc_img_weather?Soft:Accent;
        if(cmd_icon_count<sizeof(cmd_icons)/sizeof(cmd_icons[0]))cmd_icons[cmd_icon_count++]={i,c};
    }
    return i;
}
void cmd_apply_palette(){
    for(size_t i=0;i<cmd_color_count;++i){
        const auto &r=cmd_colors[i];set_color(r.obj,r.prop,cmd_theme_hex(r.color),r.selector);
    }
    for(size_t i=0;i<cmd_icon_count;++i){
        const auto &r=cmd_icons[i];lv_obj_set_style_image_recolor(r.obj,lv_color_hex(cmd_theme_hex(r.color)),0);
        lv_obj_set_style_image_recolor_opa(r.obj,key_theme==KeyThemeLime?LV_OPA_TRANSP:LV_OPA_COVER,0);
    }
}
const char *cmd_app_names[]={"Helium","Discord","Steam"};
const lv_image_dsc_t *cmd_app_assets[]={&cc_img_helium,&cc_img_discord,&cc_img_steam};
void cmd_pos(lv_obj_t *o,int x,int y,int w,int h) {
    if(!o)return;
    lv_obj_set_align(o,LV_ALIGN_TOP_LEFT);
    lv_obj_set_pos(o,x,y);lv_obj_set_size(o,w,h);
}
void cmd_label(lv_obj_t *o,int x,int y,int w,const lv_font_t *f,uint32_t color) {
    if(!o)return;
    cmd_pos(o,x,y,w,lv_font_get_line_height(f));
    lv_obj_set_style_text_align(o,LV_TEXT_ALIGN_LEFT,0);
    lv_obj_set_style_text_font(o,f,0);cmd_theme_color(o,LV_STYLE_TEXT_COLOR,color);
}
void cmd_color(lv_obj_t *o,uint32_t c){cmd_theme_color(o,LV_STYLE_BG_COLOR,c);}
void cmd_outline(lv_obj_t *o){lv_obj_set_style_border_width(o,1,0);cmd_theme_color(o,LV_STYLE_BORDER_COLOR,Line);lv_obj_set_style_radius(o,9,0);}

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
    if(cmd_title){
        dashboard_focus=focus;
        lv_obj_set_hidden(dash_media,focus);lv_obj_set_hidden(dash_timer,!focus);
        lv_obj_set_hidden(dash_event,!focus);lv_obj_set_hidden(dash_clock_stats,true);
        lv_obj_set_hidden(dash_output,false);lv_obj_set_hidden(dash_weather_city,true);
        dashboard_text(cmd_title,focus?"FOCUS MODE":"BATDECK");
        dashboard_text(cmd_subtitle,focus?"WORK SESSION":"COMMAND CENTER");
        // One compact status line in both modes, leaving the touchscreen for commands.
        lv_obj_set_y(cmd_launch,focus?163:106);
        for(int i=0;i<3;++i){
            int y=focus?(i==0?180:i==1?249:318):(i==0?123:i==1?210:298);
            int h=focus?(i==2?68:69):(i==0?87:88);
            auto *button=dashboard_controls[4+i];
            cmd_pos(button,456,y,332,h);
            cmd_label(dash_app_labels[i],58,(h-lv_font_get_line_height(&cc_b17))/2,240,&cc_b17,Text);
            cmd_pos(cmd_app_bg[i],6,(h-40)/2,40,40);
            cmd_pos(cmd_app_bitmap[i],15,(h-22)/2,22,22);
            cmd_pos(dash_app_images[i].widget,10,(h-32)/2,32,32);
            cmd_pos(cmd_app_arrow[i],308,(h-18)/2,18,18);
            cmd_pos(cmd_app_line[i],0,h-1,332,1);
            if(dash_app_fallbacks[i]){
                lv_obj_set_align(dash_app_fallbacks[i],LV_ALIGN_TOP_LEFT);
                lv_obj_set_x(dash_app_fallbacks[i],-6);lv_obj_set_y(dash_app_fallbacks[i],h/2-deck_lucide_60.line_height/2);
            }
        }
        return;
    }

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
    if(cmd_title){
        cmd_theme_color(dash_volume,LV_STYLE_BG_COLOR,0x33413C,LV_PART_MAIN);
        cmd_theme_color(dash_volume,LV_STYLE_BG_COLOR,0xF4F7ED,LV_PART_KNOB);
        lv_obj_set_style_bg_opa(dash_output_menu,LV_OPA_TRANSP,0);
        for(int i=0;i<3;++i)lv_obj_set_style_bg_color(cmd_statbars[i],lv_color_hex(theme.accent),LV_PART_INDICATOR);
        lv_obj_set_style_text_color(dash_output_menu,lv_color_hex(theme.text),0);
        lv_obj_set_style_text_color(list,lv_color_hex(theme.text),0);
        cmd_apply_palette();
    }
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
    // The Command Center layout is the native 800x480 P4 view. Other sizes retain their existing geometry.
    if(W==800&&H==480){
        cmd_pos(area,0,0,W,H);
        cmd_pos(clock,12,3,776,24);
        lv_obj_set_style_bg_opa(clock,LV_OPA_TRANSP,0);
        cmd_title=cmd_text(clock,"BATDECK",0,5,140,&cc_b15,Accent);
        lv_obj_set_style_text_letter_space(cmd_title,2,0);
        cmd_subtitle=cmd_text(clock,"COMMAND CENTER",0,25,160,&cc_b11,Muted);
        lv_obj_set_style_text_letter_space(cmd_subtitle,1,0);
        lv_obj_set_hidden(cmd_title,true);lv_obj_set_hidden(cmd_subtitle,true);
        cmd_label(dash_time,0,2,68,&cc_b17,Text);
        lv_obj_set_style_text_letter_space(dash_time,0,0);
        cmd_label(dash_date,72,6,110,&cc_b11,Muted);
        lv_obj_set_style_text_letter_space(dash_date,1,0);
        cmd_pos(dash_weather_pill,184,4,125,15);
        lv_obj_set_style_bg_opa(dash_weather_pill,LV_OPA_TRANSP,0);
        cmd_pos(dash_weather_icon,0,0,60,lv_font_get_line_height(&deck_lucide_60));
        cmd_theme_color(dash_weather_icon,LV_STYLE_TEXT_COLOR,Soft);
        lv_obj_set_style_transform_pivot_x(dash_weather_icon,0,0);
        lv_obj_set_style_transform_pivot_y(dash_weather_icon,0,0);
        lv_obj_set_style_transform_scale(dash_weather_icon,64,0);
        cmd_weather_asset=cmd_icon(dash_weather_pill,&cc_img_weather,0,0);
        cmd_label(dash_weather,20,1,74,&cc_r12,0xC7D9C0);
        cmd_online_dot=cmd_box(clock,684,9,7,7,4,Accent);
        cmd_online=cmd_text(clock,"PC ONLINE",697,6,79,&cc_r11,Accent);
        // Quick Settings remains available by the existing top-edge swipe/hitbox.
        // No visible gear button, so every dashboard button has more room.
        cmd_box(area,12,28,776,1,0,0x34433C);

        cmd_pos(dash_media,12,34,434,352);cmd_outline(dash_media);lv_obj_set_style_radius(dash_media,12,0);
        cmd_pos(dash_art.widget,15,32,144,144);
        lv_obj_set_hidden(scrim,true);
        auto *artbase=cmd_box(dash_media,15,32,146,146,9,0x2B4136);
        lv_obj_set_style_border_width(artbase,1,0);cmd_theme_color(artbase,LV_STYLE_BORDER_COLOR,0x59705D);
        lv_obj_move_background(artbase);
        // Clip only the real cover to the existing rounded frame, leaving the
        // approved fallback untouched when there is no thumbnail.
        auto *artclip=clear_box(artbase,1,1,144,144);
        lv_obj_set_style_radius(artclip,7,0);lv_obj_set_style_clip_corner(artclip,true,0);
        lv_obj_set_parent(dash_art.widget,artclip);
        cmd_pos(dash_art.widget,0,0,144,144);
        lv_obj_set_hidden(dash_placeholder,true);
        cmd_artfallback=cmd_icon(dash_media,&cc_img_art,16,33);
        cmd_pos(cmd_artfallback,16,33,144,144);lv_image_set_inner_align(cmd_artfallback,LV_IMAGE_ALIGN_COVER);
        lv_obj_move_foreground(dash_art.widget);
        cmd_label(dash_title,176,42,244,&cc_b28,Text);
        lv_obj_set_height(dash_title,2*lv_font_get_line_height(&cc_b28)+3);
        lv_obj_set_style_text_letter_space(dash_title,-1,0);
        cmd_label(dash_artist,176,121,244,&cc_r15,0xB4C0B7);
        auto *medialabel=cmd_text(dash_media,"MEDIA SESSION",176,150,244,&cc_b11,Muted);
        lv_obj_set_style_text_letter_space(medialabel,1,0);
        const int bx[]={15,152,290},bw[]={127,128,127};
        const lv_image_dsc_t *transport_img[]={&cc_img_prev,&cc_img_play,&cc_img_next};
        for(int i=0;i<3;++i){
            auto *b=dashboard_controls[i+1];cmd_pos(b,bx[i],256,bw[i],76);
            lv_obj_set_style_radius(b,8,0);lv_obj_set_hidden(lv_obj_get_child(b,0),true);
            auto *im=cmd_icon(b,transport_img[i],(bw[i]-transport_img[i]->header.w)/2,(76-transport_img[i]->header.h)/2);
            if(i==1)cmd_play_icon=im;
        }
        cmd_pos(dash_progress,15,215,402,10);lv_bar_set_range(dash_progress,0,10000);lv_obj_set_style_bg_opa(dash_progress,LV_OPA_COVER,LV_PART_MAIN);
        cmd_seek_glint=media_seek_glint(dash_media,15,216);
        cmd_label(dash_position,15,231,85,&cc_r12,0xB5C2BB);
        cmd_label(dash_duration,332,231,85,&cc_r12,0xB5C2BB);
        lv_obj_set_style_text_align(dash_duration,LV_TEXT_ALIGN_RIGHT,0);

        cmd_pos(dash_timer,12,34,434,352);lv_obj_set_style_radius(dash_timer,11,0);
        cmd_color(dash_timer,0xD3EE8D);
        auto *focusCaption=lv_obj_get_child(dash_timer,0);
        dashboard_text(focusCaption,"FOCUS SESSION / POMODORO");
        cmd_label(focusCaption,18,16,390,&cc_b11,0x445A37);lv_obj_set_style_text_letter_space(focusCaption,1,0);
        cmd_label(dash_countdown,18,100,390,&cc_mono73,0x19251B);
        lv_obj_set_style_text_letter_space(dash_countdown,-4,0);
        cmd_text(dash_timer,"Ready for a focused session",18,167,390,&cc_r15,0x435738);
        cmd_pos(reset,18,256,194,76);cmd_pos(toggle,222,256,194,76);
        cmd_color(reset,0xD3EE8D);cmd_color(toggle,0x17251A);
        for(auto *b:{reset,toggle}){
            auto *cap=lv_obj_get_child(b,0);
            cmd_label(cap,0,27,194,&cc_r17,b==reset?0x17251A:0xD3EE8D);
            lv_obj_set_style_text_align(cap,LV_TEXT_ALIGN_CENTER,0);
            lv_obj_set_style_radius(b,8,0);
        }
        lv_obj_set_style_border_width(reset,1,0);cmd_theme_color(reset,LV_STYLE_BORDER_COLOR,0x334C30);

        cmd_pos(dash_output,456,34,332,66);
        lv_obj_set_style_radius(dash_output,7,0);lv_obj_set_style_border_width(dash_output,0,0);
        cmd_box(dash_output,0,0,3,66,0,Accent);
        for(int i=0;i<3;++i){
            int x=13+i*103;
            cmd_label(lv_obj_get_child(dash_output,i*2),x,7,93,&cc_b11,Muted);
            cmd_label(dash_stats[i],x,22,93,&cc_b24,Text);
            lv_obj_set_style_text_letter_space(dash_stats[i],-1,0);
            cmd_stat_units[i]=cmd_text(dash_output,"",x+30,35,45,&cc_b12,Muted);
            cmd_statbars[i]=lv_bar_create(dash_output);cmd_pos(cmd_statbars[i],x,57,96,3);
            lv_bar_set_range(cmd_statbars[i],0,100);
            cmd_theme_color(cmd_statbars[i],LV_STYLE_BG_COLOR,0x35413D,LV_PART_MAIN);
            lv_obj_set_style_bg_opa(cmd_statbars[i],LV_OPA_COVER,LV_PART_MAIN);
            lv_obj_set_style_bg_opa(cmd_statbars[i],LV_OPA_COVER,LV_PART_INDICATOR);
            lv_obj_set_style_bg_color(cmd_statbars[i],lv_color_hex(Accent),LV_PART_INDICATOR);
            lv_obj_set_style_radius(cmd_statbars[i],3,LV_PART_MAIN);lv_obj_set_style_radius(cmd_statbars[i],3,LV_PART_INDICATOR);
            lv_obj_set_clickable(cmd_statbars[i],false);
        }
        cmd_pos(dash_event,456,106,332,52);
        lv_obj_set_style_bg_opa(dash_event,LV_OPA_TRANSP,0);
        lv_obj_set_hidden(lv_obj_get_child(dash_event,0),true);
        cmd_icon(dash_event,&cc_img_calendar,0,15);
        cmd_event_label=dash_event_title;cmd_event_sub=dash_event_time;
        cmd_label(dash_event_title,35,8,275,&cc_b15,Text);
        cmd_label(dash_event_time,35,31,275,&cc_r12,Muted);
        cmd_box(dash_event,0,51,332,1,0,0x3D4B42);
        cmd_launch=cmd_text(area,"QUICK LAUNCH",456,106,332,&cc_b11,Muted);
        lv_obj_set_style_text_letter_space(cmd_launch,1,0);
        for(int i=0;i<3;++i){
            auto *b=dashboard_controls[4+i];
            lv_obj_set_style_bg_opa(b,LV_OPA_TRANSP,0);
            lv_obj_set_style_border_width(b,0,0);
            lv_obj_set_style_radius(b,0,0);
            cmd_app_bg[i]=cmd_box(b,6,17,34,34,7,0x24342B);
            cmd_app_bitmap[i]=cmd_icon(b,cmd_app_assets[i],12,23);
            lv_obj_move_foreground(dash_app_images[i].widget);
            cmd_app_arrow[i]=cmd_icon(b,&cc_img_arrow,298,25);
            cmd_app_line[i]=cmd_box(b,0,69,322,1,0,0x33443B);
            if(dash_app_fallbacks[i]){cmd_theme_color(dash_app_fallbacks[i],LV_STYLE_TEXT_COLOR,Soft);lv_obj_set_hidden(dash_app_fallbacks[i],true);}
        }
        auto *dock=cmd_box(area,12,394,776,78,11,0x202B29);
        lv_obj_set_style_border_width(dock,1,0);
        cmd_theme_color(dock,LV_STYLE_BORDER_COLOR,0x394B40);
        lv_obj_set_style_clip_corner(dock,true,0);
        for(auto *b:{volume,snip,lock,shortcuts})lv_obj_set_parent(b,dock);
        cmd_pos(volume,0,0,398,76);lv_obj_set_style_bg_opa(volume,LV_OPA_TRANSP,0);
        cmd_pos(mixer,12,5,116,27);
        lv_obj_set_style_bg_opa(mixer,LV_OPA_TRANSP,0);
        for(uint32_t i=0;i<lv_obj_get_child_count(mixer);++i)lv_obj_set_hidden(lv_obj_get_child(mixer,i),true);
        cmd_icon(mixer,&cc_img_mixer,0,5);
        cmd_text(mixer,"Mixer",22,5,82,&cc_b12,Accent);
        lv_obj_set_ext_click_area(mixer,8);
        cmd_label(dash_volume_value,308,10,78,&cc_b12,Text);
        lv_obj_set_style_text_align(dash_volume_value,LV_TEXT_ALIGN_RIGHT,0);
        cmd_pos(dash_volume,12,34,374,12);
        cmd_theme_color(dash_volume,LV_STYLE_BG_COLOR,0x33413C,LV_PART_MAIN);
        cmd_theme_color(dash_volume,LV_STYLE_BG_COLOR,0xF4F7ED,LV_PART_KNOB);
        lv_obj_set_style_border_width(dash_volume,0,LV_PART_KNOB);
        lv_obj_set_style_transform_width(dash_volume,-2,LV_PART_KNOB);
        lv_obj_set_style_transform_height(dash_volume,5,LV_PART_KNOB);
        lv_obj_set_ext_click_area(dash_volume,10);
        cmd_pos(dash_output_menu,12,55,374,19);
        cmd_label(dash_output_name,0,0,364,&cc_r11,0xAEBBB1);
        lv_obj_set_style_pad_all(dash_output_menu,0,0);
        lv_obj_set_style_border_width(dash_output_menu,0,0);
        lv_obj_set_style_bg_opa(dash_output_menu,LV_OPA_TRANSP,0);
        lv_obj_set_style_text_font(dash_output_menu,&cc_r11,0);
        lv_dropdown_set_symbol(dash_output_menu,"");
        const int dockx[]={398,508,628},dockw[]={110,120,146};
        lv_obj_t *actions[]={snip,lock,shortcuts};
        const lv_image_dsc_t *actionicons[]={&cc_img_snip,&cc_img_lock,&cc_img_keys};
        for(int i=0;i<3;++i){
            auto *b=actions[i];cmd_pos(b,dockx[i],0,dockw[i],76);
            lv_obj_set_style_radius(b,0,0);lv_obj_set_style_border_width(b,0,0);
            auto *cap=lv_obj_get_child(b,0);lv_obj_set_hidden(lv_obj_get_child(b,1),true);
            lv_obj_set_style_bg_opa(b,i==2?LV_OPA_COVER:LV_OPA_TRANSP,0);
            if(i==2)cmd_color(b,0xD3EE8D);
            int iconx=i==0?22:i==1?19:23;
            cmd_icon(b,actionicons[i],iconx,26);
            cmd_label(cap,iconx+31,30,dockw[i]-iconx-33,&cc_b13,i==2?0x152119:0xEAF2E9);
            if(i!=2)cmd_box(b,0,0,1,76,0,0x405047);
        }
    }
    dashboard_set_focus(false);
    apply_dashboard_theme();
}

void update_dashboard() {
    if(!dash_time)return;
    if(static_cast<int32_t>(millis()-dashboard_poll_at)<0){paint_media_seek(cmd_seek,dash_progress,dash_position,cmd_seek_glint,dash_output_menu);return;}
    dashboard_poll_at=millis()+250;
    dashboard_text(dash_time,time_service_time_text());
    if(cmd_title){
        char date[32];snprintf(date,sizeof(date),"%s",time_service_date_text());
        for(char *c=date;*c;++c)*c=static_cast<char>(toupper(static_cast<unsigned char>(*c)));
        char *year=strrchr(date,' ');if(year&&strlen(year)==5&&isdigit(year[1]))*year=0;
        dashboard_text(dash_date,date);
    }else dashboard_text(dash_date,time_service_date_text());
    deck_dashboard_t data{};deck_model_dashboard(&data);
    const bool linked=deck_model_host_linked(HostTimeoutMs);
    if(cmd_title){
        dashboard_text(cmd_online,linked?"PC ONLINE":"PC OFFLINE");
        set_color(cmd_online_dot,LV_STYLE_BG_COLOR,cmd_theme_hex(linked?Accent:Muted));
        set_color(cmd_online,LV_STYLE_TEXT_COLOR,cmd_theme_hex(linked?Accent:Muted));
    }
    if(!linked){data.title[0]=data.artist[0]=data.artwork[0]='\0';data.duration=0;data.playing=false;data.volume=-1;}
    if(cmd_seek_glint)cmd_seek.sample(data,millis());
    const auto generation=deck_image_generation();
    if(strcmp(dash_art_id,data.artwork)||dash_art_generation!=generation){
        const bool changed=strcmp(dash_art_id,data.artwork)!=0;
        if(changed||!dash_art.image){
            auto art=data.artwork[0]?deck_image_get(data.artwork):nullptr;
            lv_image_set_src(dash_art.widget,nullptr);
            lv_image_cache_drop(&dash_art.descriptor);
            dash_art.image=std::move(art);
            dash_art.frame=0;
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
        if(!cmd_seek_glint)lv_bar_set_value(dash_progress,data.position*1000/data.duration,LV_ANIM_OFF);
        char elapsed[16],total[16];
        snprintf(elapsed,sizeof(elapsed),"%d:%02d",data.position/60,data.position%60);
        snprintf(total,sizeof(total),"%d:%02d",data.duration/60,data.duration%60);
        if(!cmd_seek_glint)dashboard_text(dash_position,elapsed);
        dashboard_text(dash_duration,total);
    }

    paint_media_seek(cmd_seek,dash_progress,dash_position,cmd_seek_glint,dash_output_menu);

    if(!cmd_title){
        if(!dash_art.image){lv_obj_set_y(dash_title,49);lv_obj_set_y(dash_artist,75);}
        else{lv_obj_set_y(dash_title,24);lv_obj_set_y(dash_artist,51);}
    }else{
        lv_obj_set_hidden(dash_placeholder,true);
        lv_obj_set_hidden(cmd_artfallback,!!dash_art.image);
    }
    dashboard_text(dash_title,data.title[0]?data.title:"No media playing");dashboard_text(dash_artist,data.artist);
    dashboard_text(dash_play,data.playing?LV_SYMBOL_PAUSE:LV_SYMBOL_PLAY);
    if(cmd_play_icon){
        const auto *im=data.playing?&cc_img_pause:&cc_img_play;
        if(lv_image_get_src(cmd_play_icon)!=im)lv_image_set_src(cmd_play_icon,im);
    }
    char text[24];
    int temperature=0;
    const bool valid=sscanf(data.weather,"%d C",&temperature)==1;
    if(valid)snprintf(text,sizeof(text),"%d°C",temperature);else snprintf(text,sizeof(text),"--");
    dashboard_text(dash_weather,text);
    const char *shown=show_weather_icon(dash_weather_icon,valid?data.weather:"");
    if(cmd_weather_asset){
        const bool sunny=!strcmp(shown,"lc:e178");
        lv_obj_set_hidden(cmd_weather_asset,!sunny);
        if(sunny)lv_obj_set_hidden(dash_weather_icon,true);
    }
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
        if(cmd_statbars[i]){
            int val=0;char number[24]="--",unit[12]="";
            for(int j=0;j<count;++j)if(!strcmp(stats[j].name,names[i])){
                val=stats[j].percent;snprintf(number,sizeof(number),"%s",stats[j].value);
                snprintf(unit,sizeof(unit),"%s",stats[j].unit);break;
            }
            if(i==2&&linked&&data.gpu_temp[0]){
                sscanf(data.gpu_temp,"%d",&val);snprintf(number,sizeof(number),"%s",data.gpu_temp);
                snprintf(unit,sizeof(unit),"%s",strcmp(data.gpu_temp,"--")?"°C":"");
            }
            dashboard_text(dash_stats[i],number);
            dashboard_text(cmd_stat_units[i],unit);
            media_stat_unit(dash_stats[i],cmd_stat_units[i],13+103*i,96,number);
            
            lv_bar_set_value(cmd_statbars[i],LV_MAX(0,LV_MIN(100,val)),LV_ANIM_OFF);
        }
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
    if(cmd_title)for(int i=0;i<3;++i){
        bool known=false;
        for(int j=0;j<3;++j)if(data.apps[i][0]&&!strcmp(data.apps[i],cmd_app_names[j])){
            known=true;if(lv_image_get_src(cmd_app_bitmap[i])!=cmd_app_assets[j])lv_image_set_src(cmd_app_bitmap[i],cmd_app_assets[j]);break;
        }
        lv_obj_set_hidden(cmd_app_bitmap[i],!known||!!dash_app_images[i].image);
        if(dash_app_fallbacks[i])lv_obj_set_hidden(dash_app_fallbacks[i],known||!!dash_app_images[i].image);
    }
    dash_app_generation=generation;
    if(cmd_title){
        dashboard_text(dash_event_title,"Next event");
        char next[sizeof(data.event)+sizeof(data.event_time)+4];
        if(!linked)snprintf(next,sizeof(next),"Calendar unavailable");
        else if(!data.event[0]||!strcmp(data.event,"Calendar"))
            snprintf(next,sizeof(next),"%s",data.event_time[0]?data.event_time:"No upcoming event");
        else snprintf(next,sizeof(next),"%s%s%s",data.event,data.event_time[0]?" - ":"",data.event_time);
        dashboard_text(dash_event_time,next);
    }else{
        dashboard_text(dash_event_title,linked&&data.event[0]?data.event:"Calendar unavailable");
        dashboard_text(dash_event_time,linked?data.event_time:"");
    }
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

