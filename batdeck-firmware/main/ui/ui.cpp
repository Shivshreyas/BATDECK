// Tessera cockpit UI: a rail of four screens (keys, agents, mixer, status) beside the content.
#include "ui.h"
#include "icon_pack.h"
#include "deck_images.h"
#include "deck_model.h"
#include "time_service.h"
#include "ui_palette.h"
#include "fonts/cc_assets.h"
#include "standalone.h"
#include <Arduino.h>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>
#include <atomic>
#include <lvgl.h>
#include "src/misc/cache/instance/lv_image_cache.h"

extern const lv_font_t deck_manrope_16;
extern const lv_font_t cc_b19;
extern const lv_font_t deck_manrope_bold_30;
extern const lv_font_t deck_mono_40;
extern const lv_font_t deck_mono_72;
extern const lv_font_t fq_font_dejavu_16;
extern const lv_font_t fq_font_dejavu_20;
extern const lv_font_t fq_font_dejavu_24;
extern const lv_font_t fq_font_dejavu_28;
extern const lv_font_t fq_font_dejavu_bold_20;
extern const lv_font_t fq_font_dejavu_bold_24;
extern const lv_font_t fq_font_dejavu_bold_28;
extern const lv_font_t fq_font_dejavu_bold_40;

namespace {
/* Drawn for 1024 x 600. ui_init reads the screen's size and scales every length by sc(), so a 7" 800 x 480 screen
 * gets the same layout at about the same physical size, with text one size down (fit). */
int W=1024,H=600,Rail=84,Pad=26,Top=22,ContentW=W-Rail-2*Pad,HeadH=50,RailTop=84,RailPitch=60;
float scale=1;bool small=false;
int sc(int v) {return static_cast<int>(std::lround(v*scale));}
const lv_font_t *fit(const lv_font_t *font) {
    if(!small)return font;
    if(font==&fq_font_dejavu_20)return &fq_font_dejavu_16;
    if(font==&fq_font_dejavu_24)return &fq_font_dejavu_20;
    if(font==&fq_font_dejavu_28)return &fq_font_dejavu_24;
    if(font==&fq_font_dejavu_bold_24)return &fq_font_dejavu_bold_20;
    if(font==&fq_font_dejavu_bold_28)return &fq_font_dejavu_bold_24;
    if(font==&fq_font_dejavu_bold_40)return &fq_font_dejavu_bold_28;
    return font;  /* 16 and bold 20 are the smallest DejaVu sizes */
}
/* From a label's top to its baseline. */
int ascent(lv_obj_t *shown) {const auto *font=lv_obj_get_style_text_font(shown,LV_PART_MAIN);return lv_font_get_line_height(font)-font->base_line;}
using namespace ui_palette;
bool command_screen() {return W==800&&H==480;}
const KeyTheme &current_theme();
uint32_t view_muted();
void restyle_views();
void refresh_page_footer();
void layout_content_views();
void open_about(lv_event_t *);
void close_about();
lv_obj_t *about=nullptr,*about_slider=nullptr;

int key_theme=0;
const KeyTheme &current_theme(){return KeyThemes[key_theme];}
uint32_t mix(uint32_t from,uint32_t to,float t);
uint32_t view_muted(){return mix(KeyThemes[key_theme].text,KeyThemes[key_theme].background,.34f);}

bool classic_layout=false;
std::atomic<int> layout_to_save{-1};
std::atomic<int> theme_to_save{-1};
lv_obj_t *theme_buttons[KeyThemeCount]{};
lv_obj_t *quick_settings_card=nullptr,*quick_settings_close=nullptr,*quick_mode_buttons[2]{};
lv_obj_t *quick_layout_buttons[2]{};
lv_style_t dashboard_surface_style;
uint32_t mix(uint32_t from,uint32_t to,float t);
/* A key marked "confirm" sends its press only after this long a hold; the lock badge unlocks after LockHoldMs. */
constexpr uint32_t ConfirmMs=600,LockHoldMs=2000;
char firmware_version[32]="unknown";
/* The host pings every second; three missed pings mean nobody runs the keys. */
constexpr int64_t HostTimeoutMs=3500;
/* A pressed key stays highlighted until the host confirms it. Long multi-step
 * actions confirm late, so the highlight only gives up after this long. */
constexpr uint32_t PendingMs=10000;

enum View {ViewKeys=0,ViewAgents,ViewMixer,ViewStatus,ViewDashboard,ViewCount};
const char *const ViewIcons[ViewCount]={"lc:e0ff","lc:e1bb","lc:e162","lc:e038","lc:e0f5"};
const char *const ViewNames[ViewCount]={"keys","agents","mixer","status","dashboard"};
lv_obj_t *screen=nullptr,*views[ViewCount]{},*rail_items=nullptr,*rail_btn[DECK_RAIL_MAX]{},*rail_gl[DECK_RAIL_MAX]{};
deck_rail_item_t rail_list[DECK_RAIL_MAX]{};
int rail_count=0,rail_agents=-1;uint32_t rail_version=0;
void refresh_rail();
void build_rail();
void set_view(int next);
lv_obj_t *rail_marker=nullptr,*rail_dot=nullptr,*clock_label=nullptr,*link_label=nullptr;
lv_obj_t *offline_screen=nullptr,*offline_clock=nullptr;
Standalone desk;
std::atomic<bool> standalone_sleep{false};
void update_standalone(bool linked);
int view=ViewDashboard;
int previous_view=ViewKeys;
lv_obj_t *page_dots=nullptr;
std::atomic<int> page_position{0},page_total{1};
int navigation_start_y=-1,navigation_start_x=-1;
lv_obj_t *quick_settings=nullptr,*quick_settings_handle=nullptr,*quick_settings_slider=nullptr;
void open_quick_settings(lv_event_t *);
void close_quick_settings();
bool navigation_started_on_slider=false;
bool navigation_started_in_output_menu=false;
lv_obj_t *page_dot_items[12]{};
lv_obj_t *page_footer=nullptr,*footer_prev=nullptr,*footer_next=nullptr,*footer_position=nullptr,*footer_dots[12]{};
lv_obj_t *page_tabs[DECK_RAIL_MAX]{};
lv_obj_t *view_headers[ViewCount]{},*view_subheads[ViewCount]{},*view_home[ViewCount]{},*view_back[ViewCount]{},*view_separators[ViewCount]{};
lv_obj_t *lock_overlay=nullptr,*lock_title=nullptr,*lock_hint=nullptr,*lock_icon=nullptr;

lv_obj_t *page_motion_targets[ViewCount]{};
#if LV_USE_SNAPSHOT
lv_obj_t *page_slide_overlay=nullptr;
lv_draw_buf_t *page_slide_pending=nullptr,*page_slide_old=nullptr,*page_slide_new=nullptr;
lv_obj_t *page_slide_old_image=nullptr,*page_slide_new_image=nullptr;
uint32_t page_slide_pending_at=0;
int page_slide_direction=1,page_slide_height=0,page_slide_pending_view=-1;
int page_slide_hint=0;
uint32_t page_slide_hint_at=0;
#endif
void cancel_page_slide();
lv_obj_t *dashboard_controls[12]{};
lv_obj_t *dashboard_clock_card=nullptr;
bool dashboard_focus=false;
void dashboard_set_focus(bool focus);
void build_dashboard();
void select_dashboard_layout(bool classic);
void apply_dashboard_theme();
void refresh_command_rail();
lv_obj_t *command_rail=nullptr,*command_buttons[6]{};
void update_dashboard();
lv_obj_t *head(lv_obj_t *parent,const char *title,lv_obj_t **summary);
void animate_navigation(lv_obj_t *target, lv_anim_exec_xcb_t translate, int offset) {
    lv_anim_t animation;
    lv_anim_init(&animation);
    lv_anim_set_var(&animation,target);
    lv_anim_set_exec_cb(&animation,translate);
    lv_anim_set_values(&animation,offset,0);
    lv_anim_set_duration(&animation,220);
    lv_anim_set_path_cb(&animation,lv_anim_path_ease_out);
    lv_anim_start(&animation);
}
/* Model state that several widgets show. update() sets these on the LVGL task and bound widgets follow; a widget's
 * bindings go away with it when it is deleted. */
lv_subject_t *link_subject=nullptr;        /* 1 while the PC answers pings, else 0; -1 until update_link has looked */
lv_subject_t *lock_subject=nullptr;        /* 1 while the panel is locked */
lv_subject_t *brightness_subject=nullptr;  /* the About sheet's slider and its percentage */

/* Keys: indexed by slot (id - 1). The compact layout shows 12 slots. */
#ifdef CONFIG_TESSERA_UI_COMPACT_12
constexpr int KeyCols = 4, VisibleKeys = 12;
#else
constexpr int KeyCols = 6, VisibleKeys = DECK_MAX_BUTTONS;
#endif
lv_obj_t *keys_area=nullptr,*page_label=nullptr,*profile_label=nullptr;
lv_obj_t *keys_home=nullptr,*keys_back=nullptr;
lv_obj_t *keys[DECK_MAX_BUTTONS]{},*name_label[DECK_MAX_BUTTONS]{},*glyph_label[DECK_MAX_BUTTONS]{},*value_label[DECK_MAX_BUTTONS]{};
lv_obj_t *sub_label[DECK_MAX_BUTTONS]{},*bar_fill[DECK_MAX_BUTTONS]{},*ring_arc[DECK_MAX_BUTTONS]{};
bool gauge[DECK_MAX_BUTTONS]{};  /* ring_arc shows gauge_percent, not progress */
int bar_width[DECK_MAX_BUTTONS]{};
int ids[DECK_MAX_BUTTONS]{};
uint32_t flash_until[DECK_MAX_BUTTONS]{},base_bg[DECK_MAX_BUTTONS]{};
bool precision_labels[DECK_MAX_BUTTONS]{},precision_wells[DECK_MAX_BUTTONS]{};

/* By button id: a press waits for its answer; a new layout makes that answer stale, since the id then names
 * another key (a folder key's feedback arrives after the page it opened). Feedback nobody pressed for still shows. */
bool awaiting[DECK_MAX_BUTTONS+1]{},stale[DECK_MAX_BUTTONS+1]{};
uint32_t button_version=0,live_version=0,context_version=0;
struct ImageTile {
    std::shared_ptr<const DeckImage> image;
    lv_obj_t *widget=nullptr;
    lv_image_dsc_t descriptor{};
    uint32_t due=0;
    size_t frame=0;
    bool monochrome=false;
    uint32_t tint=0;
    std::vector<uint8_t> monochrome_pixels;
};
ImageTile images[DECK_MAX_BUTTONS];

lv_obj_t *agents_area=nullptr,*agents_summary=nullptr;
uint32_t agents_version=0,agents_dot=0;bool agents_dirty=false;  /* a hidden agents screen is rebuilt when shown */

int FaderW=163,FaderGap=18,TrackH=340,TrackW=110;  /* set by ui_init */
lv_obj_t *mixer_area=nullptr,*fader_zone[DECK_FADERS_MAX]{},*fader_fill[DECK_FADERS_MAX]{},*fader_knob[DECK_FADERS_MAX]{};
bool fader_horizontal[DECK_FADERS_MAX]{};
lv_obj_t *fader_value[DECK_FADERS_MAX]{},*fader_mute[DECK_FADERS_MAX]{},*fader_icon[DECK_FADERS_MAX]{};
deck_fader_t faders[DECK_FADERS_MAX]{};
int fader_count=0;
uint32_t fader_hold[DECK_FADERS_MAX]{},fader_sent[DECK_FADERS_MAX]{},faders_version=0;

int StatW=211,StatH=156,StatGap=14;  /* set by ui_init */
lv_obj_t *stats_area=nullptr,*stats_summary=nullptr,*stat_card[DECK_STATS_MAX]{},*stat_value[DECK_STATS_MAX]{};
lv_obj_t *stat_unit[DECK_STATS_MAX]{},*stat_fill[DECK_STATS_MAX]{},*stat_name[DECK_STATS_MAX]{};
int stat_count=-1;
uint32_t stats_version=0;

/* Shared styles: LVGL keeps one copy for all objects instead of the same local properties on each one.
 * An added style still wins over the theme; a local property (a key's own color) wins over both. */
lv_style_t flat_style,key_down_style;
void init_styles() {
    lv_style_init(&flat_style);lv_style_set_bg_opa(&flat_style,LV_OPA_COVER);lv_style_set_border_width(&flat_style,0);
    lv_style_set_pad_all(&flat_style,0);lv_style_set_shadow_width(&flat_style,0);
    /* A key under the finger: it darkens and sinks. */
    lv_style_init(&key_down_style);lv_style_set_bg_color(&key_down_style,lv_color_hex(PressedBg));
    lv_style_set_transform_width(&key_down_style,sc(-4));lv_style_set_transform_height(&key_down_style,sc(-4));
}
void flat(lv_obj_t *object,uint32_t color) {
    lv_obj_add_style(object,&flat_style,0);lv_obj_set_style_bg_color(object,lv_color_hex(color),0);
    lv_obj_set_scrollable(object,false);
}
lv_obj_t *label(lv_obj_t *parent,const char *value,int x,int y,int width,const lv_font_t *font,uint32_t color) {
    auto *result=lv_label_create(parent);lv_obj_set_pos(result,x,y);lv_obj_set_width(result,width);
    lv_label_set_text(result,value);lv_label_set_long_mode(result,LV_LABEL_LONG_DOT);
    lv_obj_set_style_text_font(result,font,0);lv_obj_set_style_text_color(result,lv_color_hex(color),0);
    lv_obj_set_height(result,lv_font_get_line_height(font));  /* one line that ends in dots, never a second line */
    return result;
}
/* A plain surface that touches pass through. */
lv_obj_t *box(lv_obj_t *parent,int x,int y,int w,int h,int radius,uint32_t color) {
    auto *item=lv_obj_create(parent);flat(item,color);lv_obj_set_pos(item,x,y);lv_obj_set_size(item,w,h);
    lv_obj_set_style_radius(item,radius,0);lv_obj_set_clickable(item,false);
    return item;
}
lv_obj_t *clear_box(lv_obj_t *parent,int x,int y,int w,int h) {
    auto *item=box(parent,x,y,w,h,0,Bg);lv_obj_set_style_bg_opa(item,LV_OPA_TRANSP,0);
    return item;
}
/* A full-screen RGB565 snapshot is about 750 KiB on the 4.3-inch panel.
 * Render each layout once; move two opaque cached images instead of 12 live widgets.
 * The temporary overlay consumes touches, preventing an action on a moving tile. */
#if LV_USE_SNAPSHOT
void free_page_snapshot(lv_draw_buf_t *&buf) {
    if(buf){lv_image_cache_drop(buf);lv_draw_buf_destroy(buf);buf=nullptr;}
}
void page_slide_release() {
    if(page_slide_overlay){lv_obj_delete(page_slide_overlay);page_slide_overlay=nullptr;}
    page_slide_old_image=page_slide_new_image=nullptr;
    free_page_snapshot(page_slide_old);free_page_snapshot(page_slide_new);
}
void page_slide_move(void *,int32_t y) {
    if(!page_slide_overlay)return;
    lv_obj_set_y(page_slide_old_image,-page_slide_direction*y);
    lv_obj_set_y(page_slide_new_image,page_slide_direction*(page_slide_height-y));
}
void cancel_page_slide() {
    if(page_slide_overlay)lv_anim_delete(page_slide_overlay,page_slide_move);
    page_slide_release();free_page_snapshot(page_slide_pending);page_slide_pending_view=-1;
}
bool can_page_slide() {
    return command_screen()&&screen&&lv_screen_active()==screen&&desk.linked&&
        deck_model_screen()==DECK_SCREEN_DECK&&!deck_model_dimmed()&&!deck_model_locked()&&!quick_settings&&!about;
}
lv_draw_buf_t *take_page_snapshot(int index) {
    if(!can_page_slide()||index<0||index>=ViewCount||!views[index])return nullptr;
    lv_obj_update_layout(views[index]);
    auto *snap=lv_snapshot_take(views[index],LV_COLOR_FORMAT_RGB565);
    if(snap&&(snap->header.w!=lv_obj_get_width(views[index])||snap->header.h!=lv_obj_get_height(views[index])))free_page_snapshot(snap);
    return snap;
}
void remember_page_for_slide(int index) {
    cancel_page_slide();page_slide_pending=take_page_snapshot(index);
    page_slide_pending_view=page_slide_pending?index:-1;page_slide_pending_at=millis();
}
void hold_outgoing_frame(int index) {
    if(!page_slide_pending||page_slide_overlay)return;
    // AD_CFG_END and AD_PAGE_POS are separate messages. Keep the old frame
    // visible while a physical swipe waits for its destination position.
    page_slide_overlay=box(views[index],0,0,page_slide_pending->header.w,page_slide_pending->header.h,0,current_theme().background);
    lv_obj_set_style_bg_opa(page_slide_overlay,LV_OPA_COVER,0);lv_obj_set_clickable(page_slide_overlay,true);
    lv_obj_add_event_cb(page_slide_overlay,[](lv_event_t *){if(auto *i=lv_indev_active())lv_indev_wait_release(i);},LV_EVENT_PRESSED,nullptr);
    auto *image=lv_image_create(page_slide_overlay);lv_image_set_src(image,page_slide_pending);lv_obj_set_pos(image,0,0);lv_obj_set_clickable(image,false);
}
bool start_page_slide(int index,int direction) {
    if(!page_slide_pending)return false;
    page_slide_release(); // remove the temporary held frame before taking the new snapshot
    page_slide_old=page_slide_pending;page_slide_pending=nullptr;page_slide_pending_view=-1;
    page_slide_new=take_page_snapshot(index);
    if(!page_slide_new||page_slide_old->header.w!=page_slide_new->header.w||page_slide_old->header.h!=page_slide_new->header.h){page_slide_release();return false;}
    page_slide_direction=direction;page_slide_height=page_slide_new->header.h;
    page_slide_overlay=box(views[index],0,0,page_slide_new->header.w,page_slide_height,0,current_theme().background);
    lv_obj_set_style_bg_opa(page_slide_overlay,LV_OPA_COVER,0);lv_obj_set_clickable(page_slide_overlay,true);
    lv_obj_add_event_cb(page_slide_overlay,[](lv_event_t *){if(auto *i=lv_indev_active())lv_indev_wait_release(i);},LV_EVENT_PRESSED,nullptr);
    page_slide_old_image=lv_image_create(page_slide_overlay);lv_image_set_src(page_slide_old_image,page_slide_old);lv_obj_set_pos(page_slide_old_image,0,0);lv_obj_set_clickable(page_slide_old_image,false);
    page_slide_new_image=lv_image_create(page_slide_overlay);lv_image_set_src(page_slide_new_image,page_slide_new);lv_obj_set_pos(page_slide_new_image,0,direction*page_slide_height);lv_obj_set_clickable(page_slide_new_image,false);
    lv_anim_t a;lv_anim_init(&a);lv_anim_set_var(&a,page_slide_overlay);lv_anim_set_exec_cb(&a,page_slide_move);
    lv_anim_set_values(&a,0,page_slide_height);lv_anim_set_duration(&a,220);lv_anim_set_path_cb(&a,lv_anim_path_ease_out);
    lv_anim_set_completed_cb(&a,[](lv_anim_t *){page_slide_release();});
    if(!lv_anim_start(&a)){page_slide_release();return false;}
    return true;
}
#else
void cancel_page_slide() {}
#endif
/* Shared Command Center card primitives. */
void cc_border(lv_obj_t *obj,uint32_t color,int radius=8){
    lv_obj_set_style_border_width(obj,1,0);lv_obj_set_style_border_color(obj,lv_color_hex(color),0);
    lv_obj_set_style_radius(obj,radius,0);
}
lv_obj_t *cc_center(lv_obj_t *parent,const char *value,const lv_font_t *font,uint32_t ink){
    auto *caption=label(parent,value,0,0,lv_obj_get_style_width(parent,LV_PART_MAIN),font,ink);
    lv_obj_set_style_text_align(caption,LV_TEXT_ALIGN_CENTER,0);lv_obj_center(caption);return caption;
}
lv_obj_t *cc_button(lv_obj_t *parent,int x,int y,int w,int h,const char *title,uint32_t bg,uint32_t ink,bool border=true){
    auto *button=lv_button_create(parent);flat(button,bg);lv_obj_set_pos(button,x,y);lv_obj_set_size(button,w,h);
    lv_obj_set_style_radius(button,8,0);
    if(border)cc_border(button,current_theme().outline);
    lv_obj_set_style_bg_color(button,lv_color_hex(mix(bg,current_theme().text,.10f)),LV_STATE_PRESSED);
    cc_center(button,title,&cc_b15,ink);return button;
}
lv_obj_t *cc_large_button(lv_obj_t *parent,int x,int y,int w,int h,const char *title,uint32_t bg,uint32_t ink,bool border=true){
    auto *button=cc_button(parent,x,y,w,h,title,bg,ink,border);
    auto *caption=lv_obj_get_child(button,0);
    lv_obj_set_style_text_font(caption,&cc_b17,0);
    lv_obj_set_height(caption,lv_font_get_line_height(&cc_b17));
    lv_obj_center(caption);
    return button;
}
/* A Lucide icon centred on (cx, cy) and drawn `px` high; the font has one size (60), smaller ones are scaled. */
lv_obj_t *glyph(lv_obj_t *parent,const char *name,int cx,int cy,int px,uint32_t color) {
    char packed[5]{};
    if(!deck_lucide_glyph(name,packed))return nullptr;
    const int line=deck_lucide_60.line_height;
    auto *item=label(parent,packed,cx-30,cy-line/2,60,&deck_lucide_60,color);
    lv_obj_set_style_text_align(item,LV_TEXT_ALIGN_CENTER,0);lv_obj_set_clickable(item,false);
    if(px!=60){
        lv_obj_set_style_transform_pivot_x(item,30,0);lv_obj_set_style_transform_pivot_y(item,line/2,0);
        lv_obj_set_style_transform_scale(item,px*256/60,0);
    }
    return item;
}
/* A full circle that fills clockwise from the top for 0..100, with no knob and no touch of its own. */
lv_obj_t *make_ring(lv_obj_t *parent,int size,int width,uint32_t track,uint32_t fill,int value) {
    auto *arc=lv_arc_create(parent);lv_obj_set_size(arc,size,size);
    lv_arc_set_rotation(arc,270);lv_arc_set_bg_angles(arc,0,360);lv_arc_set_range(arc,0,100);lv_arc_set_value(arc,value);
    lv_obj_remove_style(arc,nullptr,LV_PART_KNOB);lv_obj_set_clickable(arc,false);
    lv_obj_set_style_arc_width(arc,width,LV_PART_MAIN);lv_obj_set_style_arc_width(arc,width,LV_PART_INDICATOR);
    lv_obj_set_style_arc_color(arc,lv_color_hex(track),LV_PART_MAIN);lv_obj_set_style_arc_color(arc,lv_color_hex(fill),LV_PART_INDICATOR);
    return arc;
}
const char *fallback_icon(const char *name) {
    struct Entry{const char *name,*symbol;};
    static const Entry values[]={
      {"ok",LV_SYMBOL_OK},{"close",LV_SYMBOL_CLOSE},{"settings",LV_SYMBOL_SETTINGS},
      {"home",LV_SYMBOL_HOME},{"folder",LV_SYMBOL_DIRECTORY},{"download",LV_SYMBOL_DOWNLOAD},
      {"refresh",LV_SYMBOL_REFRESH},{"play",LV_SYMBOL_PLAY},{"pause",LV_SYMBOL_PAUSE},
      {"stop",LV_SYMBOL_STOP},{"plus",LV_SYMBOL_PLUS},{"minus",LV_SYMBOL_MINUS},
      {"loop",LV_SYMBOL_LOOP},{"list",LV_SYMBOL_LIST},{"upload",LV_SYMBOL_UPLOAD},
      {"bolt",LV_SYMBOL_CHARGE},{"bell",LV_SYMBOL_BELL},{"wifi",LV_SYMBOL_WIFI},
      {"trash",LV_SYMBOL_TRASH},{"edit",LV_SYMBOL_EDIT}};
    for(const auto& item:values)if(!strcmp(name,item.name))return item.symbol;
    return LV_SYMBOL_OK;
}
int slot_of(lv_event_t *event) {return static_cast<int>(reinterpret_cast<intptr_t>(lv_event_get_user_data(event)));}
void *slot_data(int slot) {return reinterpret_cast<void*>(static_cast<intptr_t>(slot));}

/* Set a color only when it differs: LVGL redraws the object on every set, even to the same value. */
void set_color(lv_obj_t *object,lv_style_prop_t prop,uint32_t hex,lv_style_selector_t selector=0) {
    const lv_color_t color=lv_color_hex(hex);lv_style_value_t value{};
    if(lv_obj_get_local_style_prop(object,prop,&value,selector)==LV_STYLE_RES_FOUND&&lv_color_eq(value.color,color))return;
    value.color=color;lv_obj_set_local_style_prop(object,prop,value,selector);
}

/* ---- Keys ---------------------------------------------------------------------------------------- */
// The stored raster remains immutable. Preserve its existing transparency and
// luminance detail, but render the active theme's one ink color. For an opaque
// flat-background icon, remove the background using the corner color.
bool precision_image_has_shape(const DeckImage &image){
    if(image.frames.empty()||image.frames[0].size()<4)return false;
    const auto &f=image.frames[0];size_t visible=0,opaque=0;uint8_t lo[3]={255,255,255},hi[3]={0,0,0};
    for(size_t i=0;i+3<f.size();i+=4){
        if(f[i+3]<12)continue;
        ++visible;if(f[i+3]>245)++opaque;
        for(int c=0;c<3;++c){lo[c]=LV_MIN(lo[c],f[i+c]);hi[c]=LV_MAX(hi[c],f[i+c]);}
    }
    if(!visible)return false;
    const size_t total=f.size()/4;
    // An originally transparent monochrome icon is valid; a solid rectangle
    // without detail is not (display a generic image glyph instead).
    return opaque<total*9/10||hi[0]-lo[0]>22||hi[1]-lo[1]>22||hi[2]-lo[2]>22;
}
void precision_mask(ImageTile &value,const std::vector<uint8_t> &source){
    auto &out=value.monochrome_pixels;out.resize(source.size());
    const int w=value.image->width,h=value.image->height;
    const size_t corners[]={0,static_cast<size_t>(w-1)*4,static_cast<size_t>(h-1)*w*4,static_cast<size_t>(w*h-1)*4};
    int bg[3]={source[0],source[1],source[2]};
    bool remove_bg=true;
    for(auto i:corners){
        if(source[i+3]<245)remove_bg=false;
        for(int c=0;c<3;++c)if(LV_ABS(static_cast<int>(source[i+c])-bg[c])>22)remove_bg=false;
    }
    const uint8_t b=value.tint&255,g=(value.tint>>8)&255,r=(value.tint>>16)&255;
    for(size_t i=0;i+3<source.size();i+=4){
        const int luma=(source[i]*19+source[i+1]*183+source[i+2]*54)/256;
        int weight=120+luma*135/255;
        if(remove_bg){
            const int diff=LV_MAX(LV_ABS(static_cast<int>(source[i])-bg[0]),LV_MAX(LV_ABS(static_cast<int>(source[i+1])-bg[1]),LV_ABS(static_cast<int>(source[i+2])-bg[2])));
            weight=weight*LV_CLAMP(0,(diff-13)*255/85,255)/255;
        }
        out[i]=b;out[i+1]=g;out[i+2]=r;out[i+3]=source[i+3]*weight/255;
    }
}
void image_frame(ImageTile& value) {
    value.descriptor.header.magic=LV_IMAGE_HEADER_MAGIC;value.descriptor.header.cf=LV_COLOR_FORMAT_ARGB8888;
    value.descriptor.header.w=value.image->width;value.descriptor.header.h=value.image->height;
    value.descriptor.header.stride=value.image->width*4;
    const auto &source=value.image->frames[value.frame];
    if(value.monochrome){precision_mask(value,source);value.descriptor.data=value.monochrome_pixels.data();}
    else value.descriptor.data=source.data();
    value.descriptor.data_size=source.size();lv_image_cache_drop(&value.descriptor);
    lv_image_set_src(value.widget,&value.descriptor);lv_obj_invalidate(value.widget);
    value.due=millis()+value.image->durations[value.frame];
}
void pulse_opa(void *object,int32_t value) {lv_obj_set_style_bg_opa(static_cast<lv_obj_t*>(object),static_cast<lv_opa_t>(value),0);}
/* Key release: a quick 100 ms opacity fade back to full after the press-shrink snaps back. */
void key_released(lv_event_t *event) {
    auto *tile=static_cast<lv_obj_t*>(lv_event_get_target(event));
    lv_anim_delete(tile,pulse_opa);  /* cancel any pending flash pulse first */
    lv_anim_t a;lv_anim_init(&a);lv_anim_set_var(&a,tile);lv_anim_set_exec_cb(&a,pulse_opa);
    lv_anim_set_values(&a,LV_OPA_70,LV_OPA_COVER);lv_anim_set_duration(&a,100);lv_anim_start(&a);
}
void flash(int slot,uint32_t color,uint32_t ms) {
    auto *tile=keys[slot];lv_anim_delete(tile,pulse_opa);lv_obj_set_style_bg_opa(tile,LV_OPA_COVER,0);
    const auto &theme=current_theme();
    const uint32_t shown=command_screen()?mix(theme.tile,theme.accent,color==PressedBg?.22f:color==OkBg?.36f:.10f):color;
    lv_obj_set_style_bg_color(tile,lv_color_hex(shown),0);flash_until[slot]=millis()+ms;
    if(color!=PressedBg)return;
    /* Waiting for the PC: a slow pulse says the press arrived and the action is running. */
    lv_anim_t pulse;lv_anim_init(&pulse);lv_anim_set_var(&pulse,tile);lv_anim_set_exec_cb(&pulse,pulse_opa);
    lv_anim_set_values(&pulse,LV_OPA_COVER,LV_OPA_50);lv_anim_set_duration(&pulse,450);lv_anim_set_reverse_duration(&pulse,450);
    lv_anim_set_repeat_count(&pulse,LV_ANIM_REPEAT_INFINITE);lv_anim_start(&pulse);
}
void send_press(int slot,bool hold) {
    /* Refused when a new layout arrived since this grid was built: the key at this slot may belong to it. */
    if(!deck_model_record_touch(ids[slot],hold,button_version))return;
    awaiting[ids[slot]]=true;stale[ids[slot]]=false;
    /* Without a host nothing runs the action: say so at once instead of
     * flashing as if it worked. */
    if(deck_model_host_linked(HostTimeoutMs))flash(slot,PressedBg,PendingMs);
    else flash(slot,AlertBg,500);
}
void press(lv_event_t *event) {
    const int slot=slot_of(event);
    if(slot<0||slot>=DECK_MAX_BUTTONS||!ids[slot]||deck_model_locked())return;
    send_press(slot,lv_event_get_code(event)==LV_EVENT_LONG_PRESSED);
}
/* A confirm key: a ring fills over ConfirmMs while the finger stays, and only then is the press sent
 * (by update()); lifting the finger or sliding off early sends nothing. */
lv_obj_t *confirm_ring=nullptr;int confirm_slot=-1;uint32_t confirm_started=0;
void confirm_fill(void *arc,int32_t value) {lv_arc_set_value(static_cast<lv_obj_t*>(arc),value);}
void confirm_stop() {if(confirm_ring)lv_obj_delete(confirm_ring);confirm_ring=nullptr;confirm_slot=-1;}  /* the delete ends its anim */
void confirm_touch(lv_event_t *event) {
    const int slot=slot_of(event);
    if(slot<0||slot>=DECK_MAX_BUTTONS||!ids[slot])return;
    confirm_stop();
    if(lv_event_get_code(event)!=LV_EVENT_PRESSED||deck_model_locked())return;
    auto *tile=keys[slot];const int size=LV_MIN(lv_obj_get_width(tile),lv_obj_get_height(tile))-sc(28);
    auto *arc=confirm_ring=make_ring(tile,size,sc(8),command_screen()?current_theme().tile:Bg,command_screen()?current_theme().accent:Accent,0);lv_obj_center(arc);
    confirm_slot=slot;confirm_started=millis();
    lv_anim_t fill;lv_anim_init(&fill);lv_anim_set_var(&fill,arc);lv_anim_set_exec_cb(&fill,confirm_fill);
    lv_anim_set_values(&fill,0,100);lv_anim_set_duration(&fill,ConfirmMs);lv_anim_start(&fill);
}
void confirm_tick() {
    if(confirm_slot<0)return;
    if(deck_model_locked()){confirm_stop();return;}
    if(millis()-confirm_started<ConfirmMs)return;
    const int slot=confirm_slot;confirm_stop();send_press(slot,false);
}
/* There is no next or previous page: a swipe right is Back, the line the Keys button sends while the keys
 * show. A swipe is never a tap on the key it started on. */
void header_back(lv_event_t *) {
    if(view==ViewStatus||view==ViewDashboard){
        set_view(ViewDashboard);deck_model_queue_line("{\"type\":\"nav\",\"do\":\"home\"}");return;
    }
    if(view==ViewKeys){
        if(deck_model_context().can_go_back)deck_model_queue_line("{\"type\":\"nav\",\"do\":\"back\"}");
        else{set_view(ViewDashboard);deck_model_queue_line("{\"type\":\"nav\",\"do\":\"home\"}");}return;
    }
    set_view(previous_view==ViewStatus?ViewDashboard:previous_view);
    char line[40];snprintf(line,sizeof(line),"{\"type\":\"view\",\"v\":%d}",view);deck_model_queue_line(line);
}
#ifdef CONFIG_TESSERA_BOARD_P4_WAVESHARE43
struct WakePointer {
    lv_indev_read_cb_t original=nullptr;
    bool raw_down=false,tracking=false,navigated=false;
    bool consumed=false,release_pending=false;
    uint32_t release_at=0;
    int start_view=ViewDashboard;
    lv_point_t start{};
} wake_pointer;
// One isolated 15ms no-contact sample is not a new finger after navigation.
// Only consumed/wake contacts need this: normal taps and sliders stay immediate.
constexpr uint32_t NavReleaseConfirmMs=25;
#endif
void dispatch_swipe(lv_dir_t dir,lv_indev_t *indev) {
    if(deck_model_locked())return;
    auto finish_contact=[&](){
#ifdef CONFIG_TESSERA_BOARD_P4_WAVESHARE43
        if(wake_pointer.original){wake_pointer.consumed=true;wake_pointer.release_pending=false;}
#endif
        if(indev)lv_indev_wait_release(indev);
    };
#if LV_USE_SNAPSHOT
    if(page_slide_overlay){finish_contact();return;}
#endif
    if(about&&command_screen()){
        if(!navigation_started_on_slider&&(dir==LV_DIR_TOP||dir==LV_DIR_RIGHT)){finish_contact();close_about();}
        return;
    }
    if(quick_settings){
        if(dir==LV_DIR_TOP&&!navigation_started_on_slider){
            finish_contact();
            close_quick_settings();
        }
        return;
    }
    if(dir==LV_DIR_BOTTOM&&navigation_start_y>=0&&navigation_start_y<sc(24)&&
       lv_screen_active()==screen&&!deck_model_dimmed()){
        finish_contact();
        open_quick_settings(nullptr);
        return;
    }
    if(!deck_model_host_linked(HostTimeoutMs))return;
    if(navigation_started_on_slider||navigation_started_in_output_menu)return;
    confirm_stop();finish_contact();
    // Quick Settings has already handled the top-edge gesture above.
    if(dir==LV_DIR_BOTTOM&&view==ViewDashboard)return;
    if(dir==LV_DIR_RIGHT&&classic_layout&&view==ViewKeys){
        set_view(ViewDashboard);deck_model_queue_line("{\"type\":\"nav\",\"do\":\"home\"}");
    }else if(command_screen()&&dir==LV_DIR_RIGHT&&(view==ViewMixer||view==ViewAgents||view==ViewKeys)){
        header_back(nullptr);
    }else if(dir==LV_DIR_TOP||dir==LV_DIR_BOTTOM){
#if LV_USE_SNAPSHOT
        page_slide_hint=dir==LV_DIR_TOP?1:-1;page_slide_hint_at=millis();
#endif
        deck_model_queue_line(dir==LV_DIR_TOP?"{\"type\":\"nav\",\"do\":\"next\"}":"{\"type\":\"nav\",\"do\":\"prev\"}");
    }
}
void swipe(lv_event_t *) {
    auto *indev=lv_indev_active();if(!indev)return;
    dispatch_swipe(lv_indev_get_gesture_dir(indev),indev);
}
#ifdef CONFIG_TESSERA_BOARD_P4_WAVESHARE43
void navigation_begin(const lv_point_t &p,lv_obj_t *object){
    navigation_start_x=p.x;navigation_start_y=p.y;
    navigation_started_on_slider=false;
    auto *output=view==ViewDashboard?dashboard_controls[8]:nullptr;
    navigation_started_in_output_menu=output&&lv_dropdown_is_open(output);
    for(;object;object=lv_obj_get_parent(object)){
        if(object==about_slider||object==quick_settings_slider||(view==ViewDashboard&&object==dashboard_controls[0]))
            navigation_started_on_slider=true;
        if(object==output)navigation_started_in_output_menu=true;
        if(view==ViewMixer)
            for(int i=0;i<fader_count;++i)if(object==fader_zone[i]||object==fader_mute[i])navigation_started_on_slider=true;
    }
}
void ambient_touched(lv_event_t *);

/* P4 has one unrotated pointer. Intercept only a new contact on a sleeping or
 * ambient deck. Wake immediately, but report RELEASED to LVGL for that entire
 * contact: no key, slider, long press, confirm or agent action can be armed.
 * Reuse the normal navigation dispatcher if raw motion is a deliberate swipe. */
void wake_pointer_read(lv_indev_t *indev,lv_indev_data_t *data){
    wake_pointer.original(indev,data);
    const bool pressed=data->state==LV_INDEV_STATE_PRESSED;
    if(wake_pointer.tracking||wake_pointer.consumed){
        const uint32_t now=millis();
        if(!pressed){
            if(!wake_pointer.release_pending){wake_pointer.release_pending=true;wake_pointer.release_at=now;}
            if(now-wake_pointer.release_at>=NavReleaseConfirmMs){
                wake_pointer.tracking=false;wake_pointer.consumed=false;
                wake_pointer.raw_down=false;wake_pointer.release_pending=false;
            }
            data->state=LV_INDEV_STATE_RELEASED;
            return;
        }
        if(wake_pointer.release_pending){
            if(now-wake_pointer.release_at>=NavReleaseConfirmMs){
                wake_pointer.tracking=false;wake_pointer.consumed=false;wake_pointer.raw_down=false;
            }
            wake_pointer.release_pending=false;
        }
        if(wake_pointer.consumed&&!wake_pointer.tracking){
            // Preserve the physical contact latch even if a view/layout was rebuilt.
            data->state=LV_INDEV_STATE_RELEASED;
            return;
        }
    }
    if(pressed&&!wake_pointer.raw_down&&desk.linked&&!deck_model_locked()&&
       (deck_model_dimmed()||deck_model_screen()==DECK_SCREEN_AMBIENT)){
        wake_pointer.tracking=true;wake_pointer.navigated=false;wake_pointer.start=data->point;
        if(deck_model_screen()==DECK_SCREEN_AMBIENT)ambient_touched(nullptr);
        else deck_model_request_wake();
        wake_pointer.start_view=view;
        lv_point_t point=data->point;
        navigation_begin(point,lv_indev_search_obj(lv_screen_active(),&point));
    }
    wake_pointer.raw_down=pressed;
    if(!wake_pointer.tracking)return;
    if(pressed&&!wake_pointer.navigated&&view==wake_pointer.start_view&&!deck_model_locked()){
        const int dx=data->point.x-wake_pointer.start.x,dy=data->point.y-wake_pointer.start.y;
        const int ax=LV_ABS(dx),ay=LV_ABS(dy);
        // Match the active pointer's 40px navigation threshold, with a clear
        // dominant axis so a diagonal wake/tap cannot accidentally navigate.
        if(LV_MAX(ax,ay)>=40&&LV_MAX(ax,ay)*2>=LV_MIN(ax,ay)*3){
            wake_pointer.navigated=true;
            dispatch_swipe(ax>ay?(dx>0?LV_DIR_RIGHT:LV_DIR_LEFT):(dy>0?LV_DIR_BOTTOM:LV_DIR_TOP),nullptr);
        }
    }
    // Hide the wake contact from object hit-testing and callbacks until lift.
    data->state=LV_INDEV_STATE_RELEASED;

}
#endif
/* A touch on a dimmed panel only wakes it, wherever it lands, and never
 * reaches a key: the indev ignores the rest of the touch until release. */
void wake_touch(lv_event_t *event) {
    if (!desk.linked) {
        desk.touch(millis());
        standalone_sleep.store(false);
    }
    if(!deck_model_dimmed())return;
    deck_model_request_wake();
    auto *indev=static_cast<lv_indev_t*>(lv_event_get_target(event));
    lv_indev_stop_processing(indev);lv_indev_wait_release(indev);
}
/* The deck: six by three keys, each in the slot its id names, so the panel shows what the editor shows. */
uint32_t image_generation=0;bool image_missing=false;  /* a key waits for an image the host has not sent yet */
struct ImageWait {char icon[DECK_ICON_NAME_MAX+1];int cx,cy,icon_size;bool single;} image_wait[DECK_MAX_BUTTONS]{};  /* where it goes */
char asked_images[DECK_MAX_BUTTONS][64]{};uint32_t asked_layout=0,asked_at=0;
bool ask_once(const char *icon) {  /* each rebuild while images stream in would ask again and crowd out touches */
    if(asked_layout!=deck_model_buttons_version()||millis()-asked_at>60000){memset(asked_images,0,sizeof(asked_images));asked_layout=deck_model_buttons_version();asked_at=millis();}
    for(auto& asked:asked_images){if(!strncmp(asked,icon,sizeof(asked_images[0])-1))return false;if(!asked[0]){snprintf(asked,sizeof(asked_images[0]),"%s",icon);return true;}}
    return false;
}
/* The editor's Text size and Bold. There is no bold 16 px font, so bold at 16 uses bold 20. */
const lv_font_t *title_font(const deck_button_t& value) {
    switch(value.title_size) {
      case 20:return fit(value.title_bold?&fq_font_dejavu_bold_20:&fq_font_dejavu_20);
      case 24:return fit(value.title_bold?&fq_font_dejavu_bold_24:&fq_font_dejavu_24);
      case 28:return fit(value.title_bold?&fq_font_dejavu_bold_28:&fq_font_dejavu_28);
      default:return value.title_bold?&fq_font_dejavu_bold_20:&fq_font_dejavu_16;
    }
}
/* The ring's inside is about 88 px wide: longer values ("3.8GHz", "302rpm") step down a size instead of spilling over. */
const lv_font_t *gauge_font(const char *text) {
    size_t n=strlen(text);
    if(small)return n<=4?&fq_font_dejavu_bold_20:&fq_font_dejavu_16;  /* a 69 px inside */
    return n<=4?&fq_font_dejavu_bold_28:n==5?&fq_font_dejavu_bold_24:&fq_font_dejavu_bold_20;
}
/* Sets a ring's value and its size, keeping the line centred where it was. */
void gauge_value(lv_obj_t *shown,const char *text) {
    const lv_font_t *font=gauge_font(text);int line=lv_font_get_line_height(font);
    int mid=lv_obj_get_style_y(shown,LV_PART_MAIN)+lv_obj_get_style_height(shown,LV_PART_MAIN)/2;
    lv_label_set_text(shown,text);lv_obj_set_style_text_font(shown,font,0);
    lv_obj_set_height(shown,line);lv_obj_set_y(shown,mid-line/2);
}
// Precision Grid: one theme, independent of stored per-button semantic colors.
uint32_t precision_well(const KeyTheme &t){return mix(t.tile,t.accent,.10f);}
uint32_t precision_well_line(const KeyTheme &t){return mix(t.outline,t.accent,.26f);}
void precision_name(lv_obj_t *name,int width,int height){
    lv_obj_set_width(name,width-14);lv_obj_set_style_text_align(name,LV_TEXT_ALIGN_CENTER,0);
    lv_label_set_long_mode(name,LV_LABEL_LONG_WRAP);lv_obj_set_height(name,LV_SIZE_CONTENT);lv_obj_update_layout(name);
    const int max_height=2*lv_font_get_line_height(&cc_b19);
    if(lv_obj_get_height(name)>max_height){lv_label_set_long_mode(name,LV_LABEL_LONG_DOT);lv_obj_set_height(name,max_height);}
    lv_obj_set_pos(name,7,78+(height-84-lv_obj_get_height(name))/2);
}
void precision_separators(lv_obj_t *tile,int col,int row,int cells,int width,int height,const KeyTheme &t){
    if(col+cells<KeyCols)box(tile,width-1,0,1,height,0,t.outline);
    if(row<2)box(tile,0,height-1,width,1,0,t.outline);
}
void build_keys() {
    const auto &theme=KeyThemes[key_theme];
    lv_obj_set_style_bg_color(views[ViewKeys],lv_color_hex(theme.background),0);
    lv_obj_set_style_bg_opa(views[ViewKeys],LV_OPA_COVER,0);
    lv_obj_set_style_text_color(page_label,lv_color_hex(theme.text),0);
    /* Versions read before the copy: a change that lands during it bumps them again and is drawn next tick. */
    const uint32_t buttons_now=deck_model_buttons_version(),live_now=deck_model_live_version();
    if(button_version!=buttons_now)for(int id=0;id<=DECK_MAX_BUTTONS;++id)if(awaiting[id]){stale[id]=true;awaiting[id]=false;}
    image_missing=false;image_generation=deck_image_generation();
    memset(name_label,0,sizeof(name_label));memset(glyph_label,0,sizeof(glyph_label));memset(value_label,0,sizeof(value_label));
    memset(sub_label,0,sizeof(sub_label));memset(bar_fill,0,sizeof(bar_fill));memset(ring_arc,0,sizeof(ring_arc));memset(gauge,0,sizeof(gauge));
    memset(image_wait,0,sizeof(image_wait));
    confirm_ring=nullptr;confirm_slot=-1;  /* the clean below deletes a ring in progress */
    lv_obj_clean(keys_area);for(auto& image:images){lv_image_cache_drop(&image.descriptor);image=ImageTile{};}
    memset(keys,0,sizeof(keys));memset(ids,0,sizeof(ids));memset(flash_until,0,sizeof(flash_until));
    memset(precision_labels,0,sizeof(precision_labels));memset(precision_wells,0,sizeof(precision_wells));
    const bool precision=command_screen();
    if(precision){
        lv_obj_set_style_bg_opa(keys_area,LV_OPA_COVER,0);set_color(keys_area,LV_STYLE_BG_COLOR,theme.tile);
        lv_obj_set_style_radius(keys_area,15,0);lv_obj_set_style_clip_corner(keys_area,true,0);
        lv_obj_set_style_border_width(keys_area,1,0);set_color(keys_area,LV_STYLE_BORDER_COLOR,theme.outline);
        lv_obj_set_style_border_post(keys_area,true,0);
    }
    const int Gap=precision?0:sc(8);
    const int grid_width=lv_obj_get_style_width(keys_area,LV_PART_MAIN);
    const int grid_height=lv_obj_get_style_height(keys_area,LV_PART_MAIN);
    const int width_with_gap=grid_width+Gap,height_with_gap=grid_height+Gap;
    const int count=deck_model_button_count();
    bool covered[DECK_MAX_BUTTONS]{};
    for(int n=0;n<count;++n){deck_button_t wide{};
        if(deck_model_get_button(n,&wide)&&wide.id>=1&&wide.id<=DECK_MAX_BUTTONS)
            for(int extra=1;extra<wide.span&&wide.id-1+extra<VisibleKeys&&(wide.id-1)%KeyCols+extra<KeyCols;++extra)covered[wide.id-1+extra]=true;}
    for(int n=0;n<count;++n) {
        deck_button_t value{};
        if(!deck_model_get_button(n,&value)||value.id<1||value.id>VisibleKeys)continue;
        const int slot=value.id-1;
        const int cells=value.span<2?1:(value.span>KeyCols-slot%KeyCols?KeyCols-slot%KeyCols:value.span);
        auto *tile=lv_button_create(keys_area);keys[slot]=tile;ids[slot]=value.id;
        const int col=slot%KeyCols,row=slot/KeyCols;
        const int x=col*width_with_gap/KeyCols,y=row*height_with_gap/3;
        const int KeyW=(col+1)*width_with_gap/KeyCols-x-Gap;
        const int KeyH=(row+1)*height_with_gap/3-y-Gap;
        const int width=(col+cells)*width_with_gap/KeyCols-x-Gap;
        lv_obj_set_pos(tile,x,y);lv_obj_set_size(tile,width,KeyH);
        base_bg[slot]=precision?theme.tile:(value.style&DECK_STYLE_BG)?value.bg:theme.tile;
        flat(tile,base_bg[slot]);lv_obj_set_style_radius(tile,precision?0:sc(16),0);
        lv_obj_set_style_border_width(tile,precision?0:1,0);lv_obj_set_style_border_color(tile,lv_color_hex(theme.outline),0);
        if(!precision&&(value.style&DECK_STYLE_BORDER)){lv_obj_set_style_border_width(tile,2,0);lv_obj_set_style_border_color(tile,lv_color_hex(value.border),0);}
        if(!precision)lv_obj_add_style(tile,&key_down_style,LV_STATE_PRESSED);
        lv_obj_set_style_bg_color(tile,lv_color_hex(precision?theme.pressed:(value.style&DECK_STYLE_BG)?mix(value.bg,theme.text,.12f):theme.pressed),LV_STATE_PRESSED);
        const bool title_top=cells==1&&value.title_position==1;
        const bool command_key=precision&&!value.has_gauge&&!value.has_progress&&(cells==1||!value.sub[0]);
        const uint32_t icon_ink=precision?theme.accent:value.color;
        const int cx=command_key?width/2:cells>1?sc(58):KeyW/2;
        const int cy=command_key?51:cells>1?KeyH/2-sc(12):title_top?KeyH-sc(60):KeyH/2-16;
        precision_labels[slot]=command_key;
        if(command_key){
            precision_wells[slot]=true;
            auto *well=box(tile,cx-32,cy-32,65,65,LV_RADIUS_CIRCLE,precision_well(theme));
            cc_border(well,precision_well_line(theme),LV_RADIUS_CIRCLE);
        }
        auto image=deck_image_get(value.icon);
        if(!image&&!strncmp(value.icon,"im:",3)){
            image_missing=true;
            /* The host may believe the panel still has it (the cache dropped it): ask for it again. */
            if(ask_once(value.icon)){char line[96];snprintf(line,sizeof(line),"{\"type\":\"image\",\"id\":\"%.60s\"}",value.icon);deck_model_queue_line(line);}
        }
        if(cells>1&&value.ring&&value.has_progress){
            /* A ring (a timer) on the left, the time big to its right. */
            const int ring=sc(104);
            ring_arc[slot]=make_ring(tile,ring,sc(10),precision?theme.pressed:0x0A0E10,icon_ink,value.progress);lv_obj_set_pos(ring_arc[slot],sc(14),(KeyH-ring)/2);
        } else if(value.has_gauge){
            /* A ring filled to the percentage with the value inside; the badge says what is measured. */
            const int ring=sc(104);
            ring_arc[slot]=make_ring(tile,ring,sc(8),precision?theme.pressed:0x0A0E10,icon_ink,value.gauge_percent);lv_obj_set_pos(ring_arc[slot],cx-ring/2,cy-ring/2);
            gauge[slot]=true;
            auto *shown=value_label[slot]=label(tile,value.gauge_text,cx-KeyW/2,cy-18,KeyW,&fq_font_dejavu_bold_28,icon_ink);
            gauge_value(shown,value.gauge_text);
            lv_obj_set_style_text_align(shown,LV_TEXT_ALIGN_CENTER,0);
            if(value.gauge_badge[0])glyph(tile,value.gauge_badge,sc(18),sc(18),sc(20),precision?theme.accent:Muted);
        } else if(image&&(!precision||precision_image_has_shape(*image))){
            auto& target=images[slot];target.image=image;target.widget=lv_image_create(tile);target.monochrome=precision;target.tint=theme.accent;
            lv_obj_set_pos(target.widget,cx-image->width/2,cy-image->height/2);lv_obj_set_clickable(target.widget,false);
            if(command_key)lv_image_set_scale(target.widget,37*256/LV_MAX(image->width,image->height));
            else if(value.icon_size)lv_image_set_scale(target.widget,value.icon_size*256/LV_MAX(image->width,image->height));
            else if(cells==1)lv_image_set_scale(target.widget,180);
            image_frame(target);
        } else if(!(glyph_label[slot]=glyph(tile,value.icon,cx,cy,command_key?37:value.icon_size?value.icon_size:52,icon_ink))){
            auto *symbol=glyph_label[slot]=label(tile,precision&&!strncmp(value.icon,"im:",3)?LV_SYMBOL_IMAGE:fallback_icon(value.icon),command_key?cx-24:0,cy-(command_key?18:26),command_key?48:KeyW,command_key?&lv_font_montserrat_32:&lv_font_montserrat_48,icon_ink);  /* icon size, not scaled */
            lv_obj_set_style_text_align(symbol,LV_TEXT_ALIGN_CENTER,0);
        }
        if(!image&&!ring_arc[slot]&&!strncmp(value.icon,"im:",3)){
            snprintf(image_wait[slot].icon,sizeof(image_wait[slot].icon),"%s",value.icon);image_wait[slot].cx=cx;image_wait[slot].cy=cy;image_wait[slot].single=cells==1;image_wait[slot].icon_size=command_key?37:value.icon_size?value.icon_size:0;}
        const uint32_t ink=precision?theme.text:(value.style&DECK_STYLE_TEXT)?value.text:theme.text;
        if(cells>1&&!command_key){
            /* Wide key: the title and a second line to the right of the icon, a progress bar underneath. */
            const int left=value.ring?sc(130):sc(112),room=width-left-sc(14);
            name_label[slot]=label(tile,value.label,left,value.ring?sc(40):sc(30),room,fit(value.ring?&fq_font_dejavu_bold_28:&fq_font_dejavu_bold_24),ink);
            sub_label[slot]=label(tile,value.sub,left,value.ring?sc(82):sc(70),room,fit(&fq_font_dejavu_20),precision?view_muted():Muted);
            if(value.has_progress&&!value.ring){
                bar_width[slot]=room;
                auto *track=box(tile,left,KeyH-sc(38),room,sc(6),3,precision?theme.outline:Bg);
                bar_fill[slot]=box(track,0,0,room*value.progress/100,sc(6),3,icon_ink);
            }
        } else if(command_key){
            auto *name=name_label[slot]=label(tile,value.label,7,84,width-14,&cc_b19,ink);
            precision_name(name,width,KeyH);
            lv_obj_set_hidden(name,value.title_position==3);
        } else {
        /* Text size, position and bold from the editor: bottom (the default), top, middle or hidden. */
        const auto *font=value.title_dejavu?title_font(value):value.title_bold?&deck_manrope_bold_30:&deck_manrope_16;
        const int size=value.title_size?value.title_size:16;
        const int scale=value.title_dejavu?256:size*256/(value.title_bold?30:16);
        const int height=lv_font_get_line_height(font)*scale/256;
        const int room=(KeyW-2*sc(7))*256/scale;
        const int y=value.title_position==1?sc(10):value.title_position==2?(KeyH-height)/2:KeyH-height-sc(17);
        auto *name=name_label[slot]=label(tile,value.label,(KeyW-room)/2,y,room,font,ink);
        if(scale!=256){
            lv_obj_set_style_transform_pivot_x(name,room/2,0);
            lv_obj_set_style_transform_pivot_y(name,0,0);
            lv_obj_set_style_transform_scale(name,scale,0);
        }
        lv_obj_set_style_text_align(name,LV_TEXT_ALIGN_CENTER,0);lv_obj_set_hidden(name,value.title_position==3);
        }
        if(precision)precision_separators(tile,col,row,cells,width,KeyH,theme);
        /* The remaining tiny dots/ring denote configured alternate actions, not slot numbers. */
        const uint32_t mark=precision?view_muted():Muted;
        int right=width-sc(12);
        if(value.has_double)for(int dot=0;dot<2;++dot){box(tile,right-sc(8),sc(12),sc(8),sc(8),sc(4),mark);right-=sc(13);}
        if(value.has_hold){auto *ring=box(tile,right-sc(14),sc(9),sc(14),sc(14),sc(7),precision?theme.tile:Card);lv_obj_set_style_bg_opa(ring,LV_OPA_TRANSP,0);lv_obj_set_style_border_width(ring,2,0);lv_obj_set_style_border_color(ring,lv_color_hex(mark),0);}
        if(value.confirm){for(auto code:{LV_EVENT_PRESSED,LV_EVENT_RELEASED,LV_EVENT_PRESS_LOST})lv_obj_add_event_cb(tile,confirm_touch,code,slot_data(slot));continue;}
        /* With a hold action, a click is a short press only; a long press reports a hold instead. */
        lv_obj_add_event_cb(tile,press,value.has_hold?LV_EVENT_SHORT_CLICKED:LV_EVENT_CLICKED,slot_data(slot));
        if(value.has_hold)lv_obj_add_event_cb(tile,press,LV_EVENT_LONG_PRESSED,slot_data(slot));
        /* Material-style: 100 ms opacity fade-back on release, after the press-shrink snaps back. */
        lv_obj_add_event_cb(tile,key_released,LV_EVENT_RELEASED,nullptr);
    }
    /* Empty slots stay visible as faint rounded tiles matching the key card style. */
    for(int slot=0;slot<VisibleKeys;++slot)if(!keys[slot]&&!covered[slot]){
        const int col=slot%KeyCols,row=slot/KeyCols;
        const int x=col*width_with_gap/KeyCols,y=row*height_with_gap/3;
        const int width=(col+1)*width_with_gap/KeyCols-x-Gap,height=(row+1)*height_with_gap/3-y-Gap;
        auto *empty=box(keys_area,x,y,width,height,precision?0:sc(16),precision?mix(theme.tile,theme.background,.18f):theme.tile);
        if(precision){
            cc_center(empty,"-", &cc_r15,mix(theme.tile,theme.text,.32f));
            precision_separators(empty,col,row,1,width,height,theme);
        }
    }
    button_version=buttons_now;live_version=live_now;
}
/* An image that arrives for a key on show goes into that key alone. A rebuild of the grid for it redrew every key,
 * once per image, and dropped a touch in progress. */
void fill_images() {
    image_generation=deck_image_generation();image_missing=false;
    for(int slot=0;slot<DECK_MAX_BUTTONS;++slot){
        auto& wait=image_wait[slot];if(!wait.icon[0]||!keys[slot])continue;
        auto image=deck_image_get(wait.icon);
        if(!image){image_missing=true;continue;}
        wait.icon[0]='\0';
        if(command_screen()&&!precision_image_has_shape(*image))continue;
        if(glyph_label[slot]){lv_obj_delete(glyph_label[slot]);glyph_label[slot]=nullptr;}
        auto& target=images[slot];target.image=image;target.widget=lv_image_create(keys[slot]);target.monochrome=command_screen();target.tint=current_theme().accent;
        lv_obj_move_to_index(target.widget,precision_wells[slot]?1:0);  /* above the chip, under title and marks */
        lv_obj_set_pos(target.widget,wait.cx-image->width/2,wait.cy-image->height/2);lv_obj_set_clickable(target.widget,false);
        if(wait.icon_size)lv_image_set_scale(target.widget,wait.icon_size*256/LV_MAX(image->width,image->height));
        else if(wait.single)lv_image_set_scale(target.widget,180);
        image_frame(target);
    }
}
/* Labels, colors and gauge values change in place: a rebuild would drop a touch in progress. */
void update_live() {
    const uint32_t version=deck_model_live_version();  /* before the copy, as in build_keys */
    for(int n=0;n<deck_model_button_count();++n){deck_button_t item{};
        if(!deck_model_get_button(n,&item)||item.id<1||item.id>DECK_MAX_BUTTONS||!keys[item.id-1])continue;
        const int slot=item.id-1;
        if(value_label[slot]){
            if(strcmp(lv_label_get_text(value_label[slot]),item.gauge_text))gauge_value(value_label[slot],item.gauge_text);
            set_color(value_label[slot],LV_STYLE_TEXT_COLOR,command_screen()?current_theme().accent:item.color);
        }
        if(glyph_label[slot])set_color(glyph_label[slot],LV_STYLE_TEXT_COLOR,command_screen()?current_theme().accent:item.color);
        if(name_label[slot]&&strcmp(lv_label_get_text(name_label[slot]),item.label)){
            auto *name=name_label[slot];lv_label_set_text(name,item.label);
            if(precision_labels[slot])precision_name(name,lv_obj_get_style_width(keys[slot],LV_PART_MAIN),lv_obj_get_style_height(keys[slot],LV_PART_MAIN));
        }
        if(sub_label[slot]&&strcmp(lv_label_get_text(sub_label[slot]),item.sub))lv_label_set_text(sub_label[slot],item.sub);
        /* Color is not structural (deck_model same_structure), so the gauges recolor here too. */
        if(bar_fill[slot]){lv_obj_set_width(bar_fill[slot],bar_width[slot]*item.progress/100);set_color(bar_fill[slot],LV_STYLE_BG_COLOR,command_screen()?current_theme().accent:item.color);}
        if(ring_arc[slot]){lv_arc_set_value(ring_arc[slot],gauge[slot]?item.gauge_percent:item.progress);set_color(ring_arc[slot],LV_STYLE_ARC_COLOR,command_screen()?current_theme().accent:item.color,LV_PART_INDICATOR);}}
    live_version=version;
}
/* ASCII only: UTF-8 multi-byte sequences are copied untouched. */
void title_case(const char *in,char *out,size_t size) {
    bool word_start=true;size_t n=0;
    for(;*in&&n+1<size;++in,++n) {
        const char c=*in;
        out[n]=word_start&&c>='a'&&c<='z'?static_cast<char>(c-32):c;
        word_start=c==' '||c=='-'||c=='_'||c=='/';
    }
    out[n]='\0';
}
void update_context() {
    const auto context=deck_model_context();
    char name[64],page[80],profile[64];
    title_case(context.page,name,sizeof(name));title_case(context.profile,profile,sizeof(profile));
    snprintf(page,sizeof(page),"%s",!strcmp(context.page,"main")?"Shortcuts":name);
    lv_label_set_text(page_label,page);
    if(command_screen()){char caption[90];snprintf(caption,sizeof(caption),"%.50s PROFILE / %d x 3",profile,KeyCols);lv_label_set_text(profile_label,caption);}
    else lv_label_set_text(profile_label,profile);
    context_version=deck_model_context_version();refresh_page_footer();
    refresh_rail();
}

/* ---- Agents -------------------------------------------------------------------------------------- */
const char *const AgentActions[]={"allow","deny","stop","open"};
deck_agent_t lane_shown[DECK_AGENTS_MAX]{};  /* what each lane drew: a tap answers that agent, not whoever sits there now */
lv_obj_t *lane_state[DECK_AGENTS_MAX]{},*lane_text[DECK_AGENTS_MAX]{},*lane_sub[DECK_AGENTS_MAX]{};int lane_count=-1;
void set_text(lv_obj_t *shown,const char *text) {if(shown&&strcmp(lv_label_get_text(shown),text))lv_label_set_text(shown,text);}
void agent_state(const deck_agent_t& agent,char *out,size_t size) {
    snprintf(out,size,"%s%s%s",agent.state==DECK_AGENT_WAITING?"waiting for you":agent.state==DECK_AGENT_WORKING?"working":"idle",
             agent.at[0]&&agent.state!=DECK_AGENT_IDLE?" since ":"",agent.state!=DECK_AGENT_IDLE?agent.at:"");
}
const char *agent_words(const deck_agent_t& agent) {return agent.text[0]?agent.text:agent.state==DECK_AGENT_IDLE?"Ready":"Working";}
/* The same lanes with new words (a working agent's tool changes every few seconds): only those labels change.
 * A rebuild redrew most of the screen each time and dropped a tap on Open or Stop. */
bool update_agents(const deck_agent_t *list,int count) {
    if(agents_dirty||count!=lane_count)return false;
    for(int i=0;i<count;++i){const auto& was=lane_shown[i];const auto& now=list[i];
        if(strcmp(was.id,now.id)||strcmp(was.name,now.name)||was.state!=now.state||was.asks!=now.asks||!was.sub[0]!=!now.sub[0]
           ||(now.state==DECK_AGENT_WAITING&&strcmp(was.text,now.text)))return false;}  /* a question is laid out to fit */
    for(int i=0;i<count;++i){
        char state[40];agent_state(list[i],state,sizeof(state));set_text(lane_state[i],state);
        set_text(lane_text[i],agent_words(list[i]));set_text(lane_sub[i],list[i].sub);lane_shown[i]=list[i];
    }
    return true;
}
void agent_pressed(lv_event_t *event) {
    /* Locked: nobody may allow from the panel; the question still shows. No host: nobody would receive the answer. */
    if(deck_model_locked()||!deck_model_host_linked(HostTimeoutMs))return;
    const int packed=slot_of(event),index=packed>>4,action=packed&15;
    deck_agent_t list[DECK_AGENTS_MAX];const int count=deck_model_agents(list,DECK_AGENTS_MAX);
    if(index<0||index>=DECK_AGENTS_MAX||action>3)return;
    const auto& shown=lane_shown[index];int at=0;
    while(at<count&&strcmp(list[at].id,shown.id))++at;
    if(at==count||list[at].state!=shown.state||list[at].asks!=shown.asks||strcmp(list[at].text,shown.text))return;  /* changed under the finger: the rebuild redraws it */
    char line[96];
    snprintf(line,sizeof(line),"{\"type\":\"agent\",\"id\":\"%s\",\"do\":\"%s\"}",shown.id,AgentActions[action]);
    deck_model_queue_line(line);
}
/* kind: 0 the answer we expect (filled), 1 neutral, 2 refusing */
void agent_button(lv_obj_t *lane,const char *text,int x,int kind,int index,int action) {
    auto *button=lv_button_create(lane);flat(button,kind==0?Accent:Card);
    lv_obj_set_pos(button,x,sc(25));lv_obj_set_size(button,sc(132),sc(96));lv_obj_set_style_radius(button,sc(18),0);
    if(kind){lv_obj_set_style_border_width(button,2,0);lv_obj_set_style_border_color(button,lv_color_hex(kind==2?0x7A3A42:Line),0);}
    lv_obj_set_style_bg_color(button,lv_color_hex(kind==0?0x3FB87C:RailOn),LV_STATE_PRESSED);
    auto *caption=lv_label_create(button);lv_label_set_text(caption,text);
    lv_obj_set_style_text_font(caption,&fq_font_dejavu_bold_20,0);
    lv_obj_set_style_text_color(caption,lv_color_hex(kind==0?0x06130C:kind==2?0xFF8A8A:Soft),0);lv_obj_center(caption);
    lv_obj_add_event_cb(button,agent_pressed,LV_EVENT_CLICKED,slot_data((index<<4)|action));
}
void update_rail_dot() {
    deck_agent_t list[DECK_AGENTS_MAX];bool waiting=false;
    const int count=deck_model_agents(list,DECK_AGENTS_MAX);
    for(int i=0;i<count;++i)waiting=waiting||list[i].state==DECK_AGENT_WAITING;
    if(rail_dot)lv_obj_set_hidden(rail_dot,!waiting||view==ViewAgents||rail_agents<0);
}
/* Each tool's own icon (the same ones its keys use), so a lane is known at a glance. */
const char *agent_icon(const char *id) {
    return !strcmp(id,"claude")?"lc:e412":!strcmp(id,"codex")?"lc:e1bb":!strcmp(id,"zcode")?"lc:e3c6":"lc:e1bb";
}
void build_agents() {
    const uint32_t version=deck_model_agents_version();  /* before the copy, as in build_keys */
    deck_agent_t list[DECK_AGENTS_MAX];int waiting=0;
    const int count=deck_model_agents(list,DECK_AGENTS_MAX);
    if(update_agents(list,count)){agents_version=agents_dot=version;return;}
    lv_obj_clean(agents_area);lane_count=count;
    memset(lane_state,0,sizeof(lane_state));memset(lane_text,0,sizeof(lane_text));memset(lane_sub,0,sizeof(lane_sub));
    if(command_screen()){
        const auto &t=current_theme();
        const int width=lv_obj_get_style_width(agents_area,LV_PART_MAIN),height=lv_obj_get_style_height(agents_area,LV_PART_MAIN);
        const int gap=10,lane_h=(height-2*gap)/3;
        for(int i=0;i<count;++i){
            const auto &agent=lane_shown[i]=list[i];
            const bool asks=agent.state==DECK_AGENT_WAITING&&agent.asks;
            const uint32_t color=agent.state==DECK_AGENT_WAITING?Amber:agent.state==DECK_AGENT_WORKING?t.accent:view_muted();
            if(agent.state==DECK_AGENT_WAITING)++waiting;
            const uint32_t surface=agent.state==DECK_AGENT_WAITING?mix(t.tile,Amber,.075f):t.tile;
            auto *lane=box(agents_area,0,i*(lane_h+gap),width,lane_h,8,surface);cc_border(lane,t.outline);lv_obj_set_style_clip_corner(lane,true,0);
            box(lane,0,0,4,lane_h,0,color);
            auto *icon=box(lane,17,17,44,44,10,t.pressed);glyph(icon,agent_icon(agent.id),22,22,25,t.accent);
            const int buttons=asks||agent.state==DECK_AGENT_WORKING?2:1;
            const int bw=88,bgap=9,text_x=72,text_w=width-text_x-20-buttons*bw-(buttons-1)*bgap;
            char state[40];agent_state(agent,state,sizeof(state));
            lane_state[i]=label(lane,state,text_x,11,text_w,&cc_b13,color);
            label(lane,agent.name,text_x,31,text_w,&cc_b24,t.text);
            bool fits=true;
            if(agent.state==DECK_AGENT_WAITING){
                auto *asked=label(lane,agent.text,text_x,64,text_w,&cc_r17,t.text);
                lv_label_set_long_mode(asked,LV_LABEL_LONG_WRAP);lv_obj_set_height(asked,LV_SIZE_CONTENT);lv_obj_update_layout(asked);
                if(lv_obj_get_height(asked)>lane_h-74){lv_obj_set_style_text_font(asked,&cc_r15,0);lv_obj_update_layout(asked);}
                fits=strlen(agent.text)<sizeof(agent.text)-1&&lv_obj_get_height(asked)<=lane_h-74;
                lv_obj_set_height(asked,lane_h-74);
            }else{
                lane_text[i]=label(lane,agent_words(agent),text_x,64,text_w,&cc_r17,t.text);
                if(agent.sub[0])lane_sub[i]=label(lane,agent.sub,text_x,92,text_w,&cc_r15,view_muted());
            }
            auto add=[&](const char *txt,int x,int act,bool primary,bool danger){
                auto *b=cc_large_button(lane,x,(lane_h-56)/2,bw,56,txt,primary?t.accent:t.pressed,primary?t.background:danger?Red:t.text);
                lv_obj_add_event_cb(b,agent_pressed,LV_EVENT_CLICKED,slot_data((i<<4)|act));
            };
            const int right=width-14-bw;
            if(asks){add("Deny",right-bw-bgap,1,false,true);if(fits)add("Allow",right,0,true,false);}
            else if(agent.state==DECK_AGENT_WORKING){add("Open",right-bw-bgap,3,false,false);add("Stop",right,2,false,true);}
            else add("Open",right,3,false,false);
        }
        if(!count){glyph(agents_area,"lc:e1bb",width/2,height/2-48,64,t.accent);auto *text=label(agents_area,"No agents are running",0,height/2,width,&cc_b24,t.text);lv_obj_set_style_text_align(text,LV_TEXT_ALIGN_CENTER,0);}
        agents_version=agents_dot=version;agents_dirty=false;update_rail_dot();return;
    }
    for(int i=0;i<count;++i) {
        const auto& agent=lane_shown[i]=list[i];
        const uint32_t color=agent.state==DECK_AGENT_WAITING?Amber:agent.state==DECK_AGENT_WORKING?Cyan:Line;
        if(agent.state==DECK_AGENT_WAITING)++waiting;
        auto *lane=box(agents_area,0,i*sc(160),ContentW,sc(146),sc(20),Card);lv_obj_set_style_clip_corner(lane,true,0);
        box(lane,0,0,sc(7),sc(146),0,color);
        const bool asks=agent.state==DECK_AGENT_WAITING&&agent.asks;  /* only a real question gets Allow and Deny */
        const int buttons=asks||agent.state==DECK_AGENT_WORKING?2:1,text_w=ContentW-sc(26)-buttons*sc(132)-(buttons-1)*sc(12)-sc(38);
        const int name_y=agent.state==DECK_AGENT_WAITING?sc(16):sc(24);
        const lv_font_t *name_font=fit(&fq_font_dejavu_bold_28);
        glyph(lane,agent_icon(agent.id),sc(42),name_y+lv_font_get_line_height(name_font)/2,sc(30),agent.state==DECK_AGENT_IDLE?Muted:color);
        /* The name, then its state in smaller type on about the same baseline. */
        auto *title=clear_box(lane,sc(66),name_y,LV_SIZE_CONTENT,LV_SIZE_CONTENT);
        lv_obj_set_flex_flow(title,LV_FLEX_FLOW_ROW);lv_obj_set_style_pad_column(title,sc(14),0);
        auto *name=label(title,agent.name,0,0,LV_SIZE_CONTENT,name_font,Text);
        char state[40];agent_state(agent,state,sizeof(state));
        auto *shown=lane_state[i]=label(title,state,0,0,LV_SIZE_CONTENT,fit(&fq_font_dejavu_20),agent.state==DECK_AGENT_IDLE?Muted:color);
        lv_obj_set_style_margin_top(shown,ascent(name)-ascent(shown)+1,0);
        bool fits=true;
        if(agent.state==DECK_AGENT_WAITING){
            /* A question is shown in full: nobody should allow what they cannot read. Three lines at 20 px, else
               smaller type; a question that still does not fit gets Deny only, and Claude asks in its own dialog. */
            auto *asked=label(lane,agent.text,sc(26),sc(62),text_w,fit(&fq_font_dejavu_20),Soft);
            lv_label_set_long_mode(asked,LV_LABEL_LONG_WRAP);lv_obj_set_height(asked,LV_SIZE_CONTENT);lv_obj_update_layout(asked);
            if(lv_obj_get_height(asked)>sc(76)){lv_obj_set_style_text_font(asked,small?&lv_font_montserrat_14:&fq_font_dejavu_16,0);lv_obj_update_layout(asked);}
            fits=lv_obj_get_height(asked)<=sc(80);lv_obj_set_height(asked,sc(80));
        } else {
            lane_text[i]=label(lane,agent_words(agent),sc(26),sc(68),text_w,fit(&fq_font_dejavu_20),agent.state==DECK_AGENT_IDLE?Dim:Soft);
            if(agent.sub[0]){  /* the project, behind a folder */
                glyph(lane,"lc:e0d7",sc(36),sc(113),sc(18),Dim);
                lane_sub[i]=label(lane,agent.sub,sc(54),sc(102),text_w-sc(28),fit(&fq_font_dejavu_20),Dim);
            }
        }
        const int right=ContentW-sc(20)-sc(132);
        if(asks){agent_button(lane,"Deny",right-sc(144),2,i,1);if(fits)agent_button(lane,"Allow",right,0,i,0);}
        else if(agent.state==DECK_AGENT_WAITING)agent_button(lane,"Open",right,1,i,3);  /* waiting in its own window: bring it forward */
        else if(agent.state==DECK_AGENT_WORKING){agent_button(lane,"Open",right-sc(144),1,i,3);agent_button(lane,"Stop",right,2,i,2);}
        else agent_button(lane,"Open",right,1,i,3);
    }
    if(!count){
        glyph(agents_area,"lc:e1bb",ContentW/2,sc(130),sc(72),Line);
        auto *empty=label(agents_area,"No agents are running",0,sc(190),ContentW,fit(&fq_font_dejavu_bold_24),Muted);lv_obj_set_style_text_align(empty,LV_TEXT_ALIGN_CENTER,0);
        auto *hint=label(agents_area,"Claude Code, Codex and ZCode show up here when they start",0,sc(230),ContentW,fit(&fq_font_dejavu_20),Dim);
        lv_obj_set_style_text_align(hint,LV_TEXT_ALIGN_CENTER,0);
    }
    char summary[32];
    if(waiting>1)snprintf(summary,sizeof(summary),"%d need you",waiting);
    else snprintf(summary,sizeof(summary),"%s",waiting?"One needs you":"Nobody is waiting");
    lv_label_set_text(agents_summary,summary);
    lv_obj_set_style_text_color(agents_summary,lv_color_hex(waiting?Amber:Muted),0);
    agents_version=agents_dot=version;agents_dirty=false;update_rail_dot();
}

/* ---- Mixer --------------------------------------------------------------------------------------- */
void draw_fader(int i) {
    const auto& fader=faders[i];
    if(command_screen()){
        const auto &t=current_theme();
        const bool horizontal=fader_horizontal[i];
        const int w=lv_obj_get_style_width(fader_zone[i],LV_PART_MAIN);
        const int h=lv_obj_get_style_height(fader_zone[i],LV_PART_MAIN);
        if(horizontal){
            const int fill=w*fader.level/100;
            lv_obj_set_width(fader_fill[i],LV_MAX(1,fill));lv_obj_set_hidden(fader_fill[i],!fill);
            lv_obj_set_x(fader_knob[i],LV_CLAMP(0,fill-3,w-6));
            set_color(fader_fill[i],LV_STYLE_BG_COLOR,fader.muted?t.outline:t.accent);
        }else{
            const int fill=h*fader.level/100;
            lv_obj_set_y(fader_fill[i],h-fill);lv_obj_set_height(fader_fill[i],LV_MAX(1,fill));
            lv_obj_set_hidden(fader_fill[i],!fill);
            lv_obj_set_y(fader_knob[i],LV_CLAMP(0,h-fill-3,h-6));
            set_color(fader_fill[i],LV_STYLE_BG_COLOR,fader.muted?t.outline:t.pressed);
        }
        char value[16];snprintf(value,sizeof(value),"%d%%",fader.level);
        set_text(fader_value[i],value);
        set_color(fader_mute[i],LV_STYLE_BG_COLOR,fader.muted?mix(t.tile,Red,.2f):t.pressed);
        set_color(fader_mute[i],LV_STYLE_BORDER_COLOR,fader.muted?Red:t.outline);
        if(fader_icon[i])set_color(fader_icon[i],LV_STYLE_TEXT_COLOR,fader.muted?Red:t.accent);
        return;
    }
    const int fill=TrackH*fader.level/100,knob=sc(44);
    lv_obj_set_y(fader_fill[i],TrackH-fill);lv_obj_set_height(fader_fill[i],fill);
    lv_obj_set_hidden(fader_fill[i],fill<4);
    set_color(fader_fill[i],LV_STYLE_BG_COLOR,fader.muted?Line:KeyThemes[key_theme].accent);
    lv_obj_set_y(fader_knob[i],LV_CLAMP(0,TrackH-fill-knob/2,TrackH-knob));
    char text[12];
    if(fader.muted)snprintf(text,sizeof(text),"Muted");else snprintf(text,sizeof(text),"%d %%",fader.level);
    if(strcmp(lv_label_get_text(fader_value[i]),text))lv_label_set_text(fader_value[i],text);
    set_color(fader_mute[i],LV_STYLE_BG_COLOR,fader.muted?0x3A1D24:Card);
    set_color(fader_mute[i],LV_STYLE_BORDER_COLOR,fader.muted?Red:Line);
    if(fader_icon[i])set_color(fader_icon[i],LV_STYLE_TEXT_COLOR,fader.muted?0xFF8A8A:Muted);
}
void fader_touch(lv_event_t *event) {
    const int i=slot_of(event);
    auto *indev=lv_indev_active();
    if(i<0||i>=fader_count||!indev||deck_model_locked())return;
    lv_point_t point;lv_area_t area;
    lv_indev_get_point(indev,&point);lv_obj_get_coords(fader_zone[i],&area);
    int level=(command_screen()&&fader_horizontal[i])?(point.x-area.x1)*100/LV_MAX(1,area.x2-area.x1):(area.y2-point.y)*100/LV_MAX(1,area.y2-area.y1);
    level=level<0?0:level>100?100:level;
    const bool released=lv_event_get_code(event)==LV_EVENT_RELEASED;
    fader_hold[i]=millis()+1500;faders_version=0;  /* the host's reading must not pull the knob back under the finger;
                                                   version 0: look again when the hold ends */
    if(level==faders[i].level&&!released)return;
    faders[i].level=static_cast<uint8_t>(level);draw_fader(i);
    if(!released&&millis()-fader_sent[i]<120)return;
    fader_sent[i]=millis();
    char line[96];
    snprintf(line,sizeof(line),"{\"type\":\"fader\",\"id\":\"%s\",\"level\":%d}",faders[i].id,level);
    deck_model_queue_line(line);
}
void mute_pressed(lv_event_t *event) {
    const int i=slot_of(event);
    if(i<0||i>=fader_count||deck_model_locked())return;
    faders[i].muted=!faders[i].muted;fader_hold[i]=millis()+1500;faders_version=0;draw_fader(i);
    char line[96];
    snprintf(line,sizeof(line),"{\"type\":\"mute\",\"id\":\"%s\"}",faders[i].id);
    deck_model_queue_line(line);
}
void build_faders() {
    lv_obj_clean(mixer_area);memset(fader_hold,0,sizeof(fader_hold));
    if(command_screen()){
        const auto &t=current_theme();
        const int width=lv_obj_get_style_width(mixer_area,LV_PART_MAIN),height=lv_obj_get_style_height(mixer_area,LV_PART_MAIN);
        int master=-1;for(int i=0;i<fader_count;++i)if(!strcmp(faders[i].id,"speaker"))master=i;
        const int master_w=master>=0?(classic_layout?194:150):0;
        const int gap=10,left=master>=0?master_w+gap:0,n=fader_count-(master>=0?1:0);
        int row=0;
        for(int i=0;i<fader_count;++i){
            if(i==master){
                fader_horizontal[i]=false;
                auto *card=box(mixer_area,0,0,master_w,height,10,t.accent);
                label(card,"MASTER OUTPUT",14,16,master_w-28,&cc_b13,t.background);
                const int value_scale=classic_layout?410:340;
                auto *value=fader_value[i]=label(card,"",14,44,(master_w-28)*256/value_scale,&cc_b31,t.background);
                lv_obj_set_style_transform_scale(value,value_scale,0);
                lv_obj_set_style_transform_pivot_x(value,0,0);
                lv_obj_set_style_transform_pivot_y(value,0,0);
                const int zone_y=111,zone_h=height-206,zone_w=master_w-28;
                auto *zone=fader_zone[i]=box(card,14,zone_y,zone_w,zone_h,8,mix(t.background,t.accent,.7f));lv_obj_set_clickable(zone,true);
                fader_fill[i]=box(zone,0,0,zone_w,zone_h,8,t.pressed);
                fader_knob[i]=box(zone,12,0,zone_w-24,6,3,t.text);
                for(auto code:{LV_EVENT_PRESSED,LV_EVENT_PRESSING,LV_EVENT_RELEASED})lv_obj_add_event_cb(zone,fader_touch,code,slot_data(i));
                label(card,faders[i].name,14,height-85,master_w-28,&cc_b17,t.background);
                auto *mute=fader_mute[i]=cc_large_button(card,14,height-58,master_w-28,45,"Mute",t.pressed,t.accent);
                fader_icon[i]=glyph(mute,"lc:e1ab",22,22,22,t.accent);
                lv_obj_add_event_cb(mute,mute_pressed,LV_EVENT_CLICKED,slot_data(i));draw_fader(i);continue;
            }
            fader_horizontal[i]=true;
            const int row_h=(height+gap)/LV_MAX(1,n)-gap;
            const int content=width-left;
            auto *card=box(mixer_area,left,row*(row_h+gap),content,row_h,9,t.tile);cc_border(card,t.outline);++row;
            glyph(card,faders[i].mic?"lc:e118":"lc:e1ab",24,row_h/2,24,t.accent);
            const int name_w=LV_MIN(142,content/4);
            label(card,faders[i].name,46,(row_h-lv_font_get_line_height(&cc_b17))/2,name_w,&cc_b17,t.text);
            const int track_x=46+name_w+8,track_w=LV_MAX(60,content-track_x-107);
            const int zone_h=44;
            auto *zone=fader_zone[i]=clear_box(card,track_x,(row_h-zone_h)/2,track_w,zone_h);
            lv_obj_set_clickable(zone,true);
            box(zone,0,(zone_h-12)/2,track_w,12,6,t.outline);
            fader_fill[i]=box(zone,0,(zone_h-12)/2,track_w,12,6,t.accent);
            fader_knob[i]=box(zone,0,(zone_h-20)/2,6,20,3,t.text);
            fader_value[i]=label(card,"",content-100,(row_h-lv_font_get_line_height(&cc_b17))/2,45,&cc_b17,t.text);
            lv_obj_set_style_text_align(fader_value[i],LV_TEXT_ALIGN_RIGHT,0);
            for(auto code:{LV_EVENT_PRESSED,LV_EVENT_PRESSING,LV_EVENT_RELEASED})lv_obj_add_event_cb(zone,fader_touch,code,slot_data(i));
            auto *mute=fader_mute[i]=cc_large_button(card,content-50,(row_h-44)/2,44,44,"",t.pressed,t.accent);
            fader_icon[i]=glyph(mute,faders[i].mic?"lc:e118":"lc:e1ab",22,22,24,t.accent);
            lv_obj_add_event_cb(mute,mute_pressed,LV_EVENT_CLICKED,slot_data(i));draw_fader(i);
        }
        if(!fader_count){auto *empty=label(mixer_area,"The PC has not sent its sound yet",0,height/2,width,&cc_b17,view_muted());lv_obj_set_style_text_align(empty,LV_TEXT_ALIGN_CENTER,0);}
        return;
    }
    const int card_h=H-2*Top-HeadH;
    FaderW=(ContentW-LV_MAX(0,fader_count-1)*FaderGap)/LV_MAX(1,fader_count);
    TrackW=LV_MIN(58,FaderW-16);TrackH=card_h-158;
    for(int i=0;i<fader_count;++i) {
        auto *card=clear_box(mixer_area,0,0,FaderW,card_h);
        fader_value[i]=label(card,"",0,sc(12),FaderW,&deck_manrope_bold_30,Text);lv_obj_set_style_text_align(fader_value[i],LV_TEXT_ALIGN_CENTER,0);
        const int bar=8,knob=44,name_y=card_h-86,mute_y=card_h-52,disc=40;
        auto *zone=fader_zone[i]=clear_box(card,(FaderW-TrackW)/2,52,TrackW,TrackH);lv_obj_set_clickable(zone,true);
        box(zone,(TrackW-bar)/2,0,bar,TrackH,bar/2,Line);
        fader_fill[i]=box(zone,(TrackW-bar)/2,0,bar,TrackH,bar/2,KeyThemes[key_theme].accent);
        fader_knob[i]=box(zone,(TrackW-knob)/2,0,knob,sc(44),sc(5),Text);
        for(auto code:{LV_EVENT_PRESSED,LV_EVENT_PRESSING,LV_EVENT_RELEASED})lv_obj_add_event_cb(zone,fader_touch,code,slot_data(i));
        auto *name=label(card,faders[i].name,sc(4),name_y,FaderW-2*sc(4),&deck_manrope_16,Soft);lv_obj_set_style_text_align(name,LV_TEXT_ALIGN_CENTER,0);
        auto *mute=fader_mute[i]=lv_button_create(card);flat(mute,Card);
        lv_obj_set_pos(mute,(FaderW-disc)/2,mute_y);lv_obj_set_size(mute,disc,disc);lv_obj_set_style_radius(mute,disc/2,0);
        lv_obj_set_style_border_width(mute,2,0);
        fader_icon[i]=glyph(mute,faders[i].mic?"lc:e118":"lc:e1ab",disc/2-2,disc/2-2,sc(32),Muted);
        lv_obj_add_event_cb(mute,mute_pressed,LV_EVENT_CLICKED,slot_data(i));
        draw_fader(i);
    }
    if(!fader_count){auto *empty=label(mixer_area,"The PC has not sent its sound yet",0,sc(240),ContentW,fit(&fq_font_dejavu_20),Dim);lv_obj_set_style_text_align(empty,LV_TEXT_ALIGN_CENTER,0);
        lv_obj_set_ignore_layout(empty,true);}
}
void sync_faders() {
    deck_fader_t latest[DECK_FADERS_MAX]{};
    const int count=deck_model_faders(latest,DECK_FADERS_MAX);
    bool same=count==fader_count&&mixer_area&&lv_obj_get_child_count(mixer_area)>0;
    for(int i=0;same&&i<count;++i)same=!strcmp(latest[i].id,faders[i].id)&&!strcmp(latest[i].name,faders[i].name)&&latest[i].mic==faders[i].mic;
    const uint32_t now=millis();
    if(!same){memcpy(faders,latest,sizeof(faders));fader_count=count;build_faders();}
    bool held=false;
    if(same)for(int i=0;i<count;++i){
        if(fader_hold[i]&&static_cast<int32_t>(now-fader_hold[i])<0){held=true;continue;}
        fader_hold[i]=0;
        if(latest[i].level==faders[i].level&&latest[i].muted==faders[i].muted&&latest[i].color==faders[i].color)continue;
        faders[i]=latest[i];draw_fader(i);
    }
    faders_version=held?0:deck_model_faders_version();  /* 0: look again next tick, until the finger is gone */
}

/* ---- Status -------------------------------------------------------------------------------------- */
void draw_stat(int i,const deck_stat_t& stat) {
    if(strcmp(lv_label_get_text(stat_name[i]),stat.name))lv_label_set_text(stat_name[i],stat.name);
    if(strcmp(lv_label_get_text(stat_value[i]),stat.value))lv_label_set_text(stat_value[i],stat.value);
    if(strcmp(lv_label_get_text(stat_unit[i]),stat.unit))lv_label_set_text(stat_unit[i],stat.unit);
    const auto &theme=KeyThemes[key_theme];
    set_color(stat_value[i],LV_STYLE_TEXT_COLOR,theme.text);
    set_color(stat_unit[i],LV_STYLE_TEXT_COLOR,Muted);
    const int track=command_screen()?lv_obj_get_style_width(lv_obj_get_parent(stat_fill[i]),LV_PART_MAIN):StatW-2*sc(20);
    const int fill=track*stat.percent/100;
    lv_obj_set_width(stat_fill[i],fill);lv_obj_set_hidden(stat_fill[i],fill<3);
    set_color(stat_fill[i],LV_STYLE_BG_COLOR,theme.accent);
    set_color(stat_card[i],LV_STYLE_BG_COLOR,stat.warn?WarnBg:theme.tile);
}
void sync_stats() {
    deck_stat_t list[DECK_STATS_MAX]{};
    const int count=deck_model_stats(list,DECK_STATS_MAX);
    int priority=0;
    for(const char *name:{"CPU load","RAM","Download","Disk"}){
        for(int i=priority;i<count;++i)if(!strcmp(list[i].name,name)){
            const auto stat=list[i];
            for(int j=i;j>priority;--j)list[j]=list[j-1];
            list[priority++]=stat;
            break;
        }
    }
    if(count!=stat_count) {
        lv_obj_clean(stats_area);stat_count=count;
        for(int i=0;i<count;++i) {
            if(command_screen()){
                const auto &t=current_theme();const int width=(lv_obj_get_style_width(stats_area,LV_PART_MAIN)-10)/2;
                const int h=LV_MAX(61,(lv_obj_get_style_height(stats_area,LV_PART_MAIN)-3*10)/4);
                auto *card=stat_card[i]=box(stats_area,0,0,width,h,8,t.tile);cc_border(card,t.outline);
                stat_name[i]=label(card,"",14,(h-lv_font_get_line_height(&cc_b17))/2,width/3,&cc_b17,view_muted());
                auto *track=box(card,width/3+12,(h-6)/2,width/3-14,6,3,t.outline);stat_fill[i]=box(track,0,0,1,6,3,t.accent);
                stat_value[i]=label(card,"",width-117,(h-lv_font_get_line_height(&cc_b24))/2,65,&cc_b24,t.text);
                lv_obj_set_style_text_align(stat_value[i],LV_TEXT_ALIGN_RIGHT,0);
                stat_unit[i]=label(card,"",width-49,h/2+3,45,&cc_b13,view_muted());continue;
            }
            const int width=StatW;
            const int inset=sc(20),inner=width-2*inset;
            auto *card=stat_card[i]=box(stats_area,0,0,width,StatH,sc(20),Card);
            stat_name[i]=label(card,"",inset,sc(10),inner,&deck_manrope_16,Muted);
            auto *row=clear_box(card,inset,sc(34),inner,sc(70));
            lv_obj_set_flex_flow(row,LV_FLEX_FLOW_ROW);lv_obj_set_flex_align(row,LV_FLEX_ALIGN_START,LV_FLEX_ALIGN_END,LV_FLEX_ALIGN_CENTER);
            lv_obj_set_style_pad_column(row,sc(6),0);
            stat_value[i]=lv_label_create(row);lv_label_set_text(stat_value[i],"");lv_obj_set_style_text_font(stat_value[i],&deck_mono_40,0);
            stat_unit[i]=lv_label_create(row);lv_label_set_text(stat_unit[i],"");lv_obj_set_style_text_font(stat_unit[i],&deck_manrope_16,0);
            lv_obj_set_style_pad_bottom(stat_unit[i],sc(9),0);
            auto *track=box(card,inset,StatH-sc(16),inner,sc(5),3,Bg);
            stat_fill[i]=box(track,0,0,0,sc(6),3,Accent);
        }
        if(!count){auto *empty=label(stats_area,"The PC has not sent its readings yet",0,sc(120),ContentW,fit(&fq_font_dejavu_20),Dim);lv_obj_set_style_text_align(empty,LV_TEXT_ALIGN_CENTER,0);
            lv_obj_set_ignore_layout(empty,true);}
    }
    const char *warned=nullptr;
    for(int i=0;i<count;++i){draw_stat(i,list[i]);if(list[i].warn&&!warned)warned=list[i].name;}
    char summary[40];
    if(warned)snprintf(summary,sizeof(summary),"%.15s is high",warned);else snprintf(summary,sizeof(summary),"%s",count?"All good":"");
    lv_label_set_text(stats_summary,summary);
    lv_obj_set_style_text_color(stats_summary,lv_color_hex(warned?Amber:Muted),0);
    stats_version=deck_model_stats_version();
}

/* ---- Rail and frame ------------------------------------------------------------------------------ */
/* The rail: one button per entry the host chose (screens and shortcuts to a page), at most seven. */
void refresh_rail() {
    if(!rail_items)return;
    const auto context=deck_model_context();
    int active=-1;
    for(int i=0;i<rail_count&&active<0;++i)
        if(rail_list[i].kind==4&&view==ViewKeys&&!strcmp(rail_list[i].profile,context.profile)&&!strcmp(rail_list[i].page,context.page))active=i;
    for(int i=0;i<rail_count&&active<0;++i)if(rail_list[i].kind<4&&rail_list[i].kind==view)active=i;
    for(int i=0;i<rail_count;++i) {
        lv_obj_set_style_bg_opa(rail_btn[i],i==active?LV_OPA_COVER:LV_OPA_TRANSP,0);
        if(rail_gl[i])lv_obj_set_style_text_color(rail_gl[i],lv_color_hex(i==active?Text:Dim),0);
    }
    if(rail_marker){lv_obj_set_hidden(rail_marker,active<0);if(active>=0)lv_obj_set_y(rail_marker,RailTop+active*RailPitch+sc(9));}
    update_rail_dot();
}
void set_view(int next) {
    if(next<0||next>=ViewCount)return;
    // Older profiles can still request Status. Use Home on BATDECK.
    if(next==ViewStatus){
        next=ViewDashboard;
        deck_model_queue_line("{\"type\":\"view\",\"v\":4}");
    }
    confirm_stop();  /* a hold on a confirm key does not outlive the screen it was made on */
    const bool changed=view!=next;
    if(changed){
#if LV_USE_SNAPSHOT
        // Capture the outgoing visible view before hiding it. A queued layout
        // may already have captured Keys; retain that earlier, unmodified frame.
        if(can_page_slide()&&(!page_slide_pending||page_slide_pending_view!=view))remember_page_for_slide(view);
        else if(!can_page_slide())cancel_page_slide();
#else
        cancel_page_slide();
#endif
    }
    if(next==ViewMixer&&changed)previous_view=view;
    view=next;
    if(page_dots)lv_obj_set_hidden(page_dots,command_screen()||view!=ViewKeys);
    if(rail_items)lv_obj_set_hidden(lv_obj_get_parent(rail_items),!deck_model_locked());
    for(int i=0;i<ViewCount;++i)lv_obj_set_hidden(views[i],i!=view);
    if(view==ViewAgents&&(agents_dirty||agents_version!=deck_model_agents_version()))build_agents();
    refresh_rail();
    refresh_command_rail();
}
/* A short light on a rail button that ran something, so the tap is seen. */
void flash_rail(int index) {
    auto *button=rail_btn[index];if(!button)return;
    lv_obj_set_style_bg_opa(button,LV_OPA_COVER,0);lv_obj_set_style_bg_color(button,lv_color_hex(OkBg),0);
    lv_timer_t *back=lv_timer_create([](lv_timer_t *timer){auto *target=static_cast<lv_obj_t*>(lv_timer_get_user_data(timer));
        if(lv_obj_is_valid(target)){lv_obj_set_style_bg_color(target,lv_color_hex(RailOn),0);refresh_rail();}lv_timer_delete(timer);},400,button);
    lv_timer_set_repeat_count(back,1);
}
void rail_pressed(lv_event_t *event) {
    const int index=slot_of(event);
    if(index<0||index>=rail_count||deck_model_locked())return;
    if(rail_list[index].kind>=4&&!deck_model_host_linked(HostTimeoutMs))return;  /* nobody on the PC would act on it */
    char line[40];
    snprintf(line,sizeof(line),"{\"type\":\"rail\",\"i\":%d}",index);
    if(rail_list[index].kind<4) {
        /* Which screen shows: the host reads the mixer often only for its screen, and counts the tap as activity. */
        char shown[32];snprintf(shown,sizeof(shown),"{\"type\":\"view\",\"v\":%d}",rail_list[index].kind);deck_model_queue_line(shown);
        /* Keys while the keys already show: back to the page before a shortcut (or the first page). Without
           this the tap changed nothing after a shortcut, and the keys button seemed dead. */
        if(rail_list[index].kind==ViewKeys&&view==ViewKeys)deck_model_queue_line(line);
        set_view(rail_list[index].kind);return;
    }
    deck_model_queue_line(line);
    if(rail_list[index].kind==5){flash_rail(index);return;}  /* runs steps on the PC: the screen stays */
    set_view(ViewKeys);
}
void build_rail() {
    deck_rail_item_t latest[DECK_RAIL_MAX]{};
    int count=deck_model_rail(latest,DECK_RAIL_MAX);
    rail_version=deck_model_rail_version();
    if(count==0)for(int k=0;k<4;++k)latest[count++].kind=static_cast<uint8_t>(k);  /* an older host: the four screens */
    bool has_keys=false;for(int i=0;i<count;++i)has_keys=has_keys||latest[i].kind==0;
    if(!has_keys&&count<DECK_RAIL_MAX){memmove(&latest[1],&latest[0],sizeof(latest[0])*static_cast<size_t>(count));latest[0]=deck_rail_item_t{};++count;}
    memcpy(rail_list,latest,sizeof(rail_list));rail_count=count;rail_agents=-1;
    lv_obj_clean(rail_items);memset(rail_btn,0,sizeof(rail_btn));memset(rail_gl,0,sizeof(rail_gl));
    rail_marker=box(rail_items,0,RailTop+sc(9),sc(4),sc(36),sc(2),Accent);
    const int x=sc(15),size=sc(54);
    for(int i=0;i<count;++i) {
        auto *button=rail_btn[i]=lv_button_create(rail_items);flat(button,RailOn);
        lv_obj_set_pos(button,x,RailTop+i*RailPitch);lv_obj_set_size(button,size,size);lv_obj_set_style_radius(button,sc(16),0);
        const char *icon=rail_list[i].kind<4?ViewIcons[rail_list[i].kind]:rail_list[i].icon;
        rail_gl[i]=glyph(button,icon,size/2,size/2,sc(28),Dim);
        if(!rail_gl[i])rail_gl[i]=glyph(button,ViewIcons[0],size/2,size/2,sc(28),Dim);
        lv_obj_add_event_cb(button,rail_pressed,LV_EVENT_CLICKED,slot_data(i));
        if(rail_list[i].kind==ViewAgents)rail_agents=i;
    }
    rail_dot=rail_agents>=0?box(rail_items,x+size-sc(13),RailTop+rail_agents*RailPitch+sc(3),sc(12),sc(12),sc(6),Amber):nullptr;
    refresh_rail();
}
void hide_when_linked(lv_obj_t *object,int32_t linked) {lv_obj_set_hidden(object,linked==1);}
void dim_when_unlinked(lv_obj_t *area,int32_t linked) {lv_obj_set_style_opa(area,linked==1?LV_OPA_COVER:LV_OPA_40,0);}
/* A card over a cockpit screen, and the screen dimmed, while the PC does not answer. */
void add_offline_card(lv_obj_t *area) {
    const int width=sc(600);
    auto *card=box(lv_obj_get_parent(area),Pad+(ContentW-width)/2,H/2-sc(80),width,sc(150),sc(22),WarnBg);
    lv_obj_set_style_border_width(card,2,0);lv_obj_set_style_border_color(card,lv_color_hex(Amber),0);
    auto *title=label(card,"PC not connected",0,sc(34),width,fit(&fq_font_dejavu_bold_28),Amber);lv_obj_set_style_text_align(title,LV_TEXT_ALIGN_CENTER,0);
    auto *hint=label(card,"Start Tessera on the PC, or check the USB cable",0,sc(86),width,fit(&fq_font_dejavu_20),Soft);lv_obj_set_style_text_align(hint,LV_TEXT_ALIGN_CENTER,0);
    lv_obj_bind_int(card,link_subject,hide_when_linked);lv_obj_bind_int(area,link_subject,dim_when_unlinked);
}
/* ---- About sheet: a long press on the logo shows the firmware, the PC link and a brightness slider. ---- */
void close_about() {if(about)lv_obj_delete(about);about=nullptr;about_slider=nullptr;}
void show_link(lv_obj_t *line,int32_t linked) {
    lv_label_set_text(line,linked==1?"PC connected":"PC not connected");set_color(line,LV_STYLE_TEXT_COLOR,linked==1?current_theme().accent:Amber);
}
void about_tapped(lv_event_t *event) {if(lv_event_get_target(event)==about)close_about();}  /* outside the card */
void brightness_moved(lv_event_t *event) {
    auto *slider=static_cast<lv_obj_t*>(lv_event_get_target(event));
    /* Every step lights the panel; the level is saved (and the host told) once, when the finger lifts. */
    deck_model_request_brightness(lv_slider_get_value(slider),lv_event_get_code(event)!=LV_EVENT_VALUE_CHANGED);
}
lv_obj_t *make_brightness_slider(lv_obj_t *card,int x,int y,int width,int height,uint32_t fill) {
    auto *slider=lv_slider_create(card);
    lv_obj_set_pos(slider,x,y);
    lv_obj_set_size(slider,width,height);
    lv_slider_set_range(slider,1,100);
    lv_slider_bind_value(slider,brightness_subject);
    lv_obj_set_style_bg_color(slider,lv_color_hex(Line),LV_PART_MAIN);
    lv_obj_set_style_bg_color(slider,lv_color_hex(fill),LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(slider,lv_color_hex(Text),LV_PART_KNOB);
    lv_obj_set_style_pad_all(slider,sc(6),LV_PART_KNOB);
    lv_obj_set_ext_click_area(slider,sc(16));
    for(auto code:{LV_EVENT_VALUE_CHANGED,LV_EVENT_RELEASED,LV_EVENT_PRESS_LOST})
        lv_obj_add_event_cb(slider,brightness_moved,code,nullptr);
    return slider;
}
lv_obj_t *quick_settings_button(lv_obj_t *card,int x,int y,int width,const char *text) {
    auto *button=lv_button_create(card);
    flat(button,RailOn);
    lv_obj_set_pos(button,x,y);
    lv_obj_set_size(button,width,sc(44));
    lv_obj_set_style_radius(button,sc(10),0);
    auto *caption=label(button,text,0,0,width-sc(12),&deck_manrope_16,Text);
    lv_obj_set_style_text_align(caption,LV_TEXT_ALIGN_CENTER,0);
    lv_obj_center(caption);
    return button;
}
void close_quick_settings() {
    if(!quick_settings)return;
    lv_obj_delete(quick_settings);
    quick_settings=nullptr;
    quick_settings_slider=nullptr;
}
void apply_quick_settings_theme() {
    const auto &theme=KeyThemes[key_theme];
    lv_obj_set_style_bg_color(quick_settings,lv_color_hex(theme.background),0);
    lv_obj_set_style_bg_color(quick_settings_card,lv_color_hex(theme.tile),0);
    lv_obj_set_style_border_color(quick_settings_card,lv_color_hex(theme.outline),0);
    lv_obj_set_style_bg_color(quick_settings_close,lv_color_hex(theme.pressed),0);
    lv_obj_set_style_text_color(lv_obj_get_child(quick_settings_close,0),lv_color_hex(theme.text),0);
    for(uint32_t i=0;i<lv_obj_get_child_count(quick_settings_card);++i){
        auto *child=lv_obj_get_child(quick_settings_card,i);
        if(lv_obj_check_type(child,&lv_label_class))lv_obj_set_style_text_color(child,lv_color_hex(theme.text),0);
    }
    lv_obj_set_style_bg_color(quick_settings_slider,lv_color_hex(theme.outline),LV_PART_MAIN);
    lv_obj_set_style_bg_color(quick_settings_slider,lv_color_hex(theme.accent),LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(quick_settings_slider,lv_color_hex(theme.text),LV_PART_KNOB);
    for(int i=0;i<2;++i){
        auto *button=quick_mode_buttons[i];
        const bool active=dashboard_focus==(i!=0);
        lv_obj_set_style_bg_color(button,lv_color_hex(active?theme.accent:theme.pressed),0);
        lv_obj_set_style_text_color(lv_obj_get_child(button,0),lv_color_hex(active?theme.background:theme.text),0);
        auto *layout_button=quick_layout_buttons[i];
        const bool selected=classic_layout==(i==0);
        lv_obj_set_style_bg_color(layout_button,lv_color_hex(selected?theme.accent:theme.pressed),0);
        lv_obj_set_style_text_color(lv_obj_get_child(layout_button,0),lv_color_hex(selected?theme.background:theme.text),0);
    }
    for(int i=0;i<KeyThemeCount;++i){
        auto *button=theme_buttons[i];
        lv_obj_set_style_border_width(button,i==key_theme?2:1,0);
        lv_obj_set_style_border_color(button,lv_color_hex(i==key_theme?theme.accent:KeyThemes[i].outline),0);
    }
}
void open_quick_settings(lv_event_t *) {
    if(quick_settings||about||deck_model_locked()||deck_model_dimmed())return;
    confirm_stop();
    quick_settings=box(screen,0,0,W,H,0,Bg);
    lv_obj_set_style_bg_opa(quick_settings,LV_OPA_70,0);
    lv_obj_set_clickable(quick_settings,true);
    lv_obj_add_event_cb(quick_settings,[](lv_event_t *event){
        if(lv_event_get_target(event)==quick_settings)close_quick_settings();
    },LV_EVENT_CLICKED,nullptr);

    if(command_screen()){
        const auto &t=current_theme();
        auto *card=quick_settings_card=box(quick_settings,0,0,W,H,0,t.background);
        lv_obj_set_clickable(card,true);
        auto *brightness=box(card,18,24,370,127,10,t.tile);cc_border(brightness,t.outline);
        glyph(brightness,"lc:e178",30,30,23,t.accent);
        label(brightness,"Brightness",20,47,200,&cc_b17,t.text);
        lv_subject_set_int(brightness_subject,deck_model_brightness());
        auto *level=label(brightness,"",230,22,120,&cc_b31,t.accent);lv_obj_set_style_text_align(level,LV_TEXT_ALIGN_RIGHT,0);
        lv_label_bind_text(level,brightness_subject,"%d%%");
        quick_settings_slider=make_brightness_slider(brightness,20,93,330,13,t.accent);
        label(card,"Dashboard layout",18,170,370,&cc_b17,t.text);
        label(card,"Dashboard mode",18,310,370,&cc_b17,t.text);
        const int button_w=180;
        for(int i=0;i<2;++i){
            auto *layout=quick_layout_buttons[i]=cc_large_button(card,18+i*190,207,button_w,75,i?"Vertical":"Classic",t.pressed,t.text);
            lv_obj_add_event_cb(layout,[](lv_event_t *event){
                const bool classic=slot_of(event)==0;
                if(classic==classic_layout)return;
                close_quick_settings();select_dashboard_layout(classic);
            },LV_EVENT_CLICKED,slot_data(i));
            auto *mode=quick_mode_buttons[i]=cc_large_button(card,18+i*190,346,button_w,75,i?"Focus":"Everyday",t.pressed,t.text);
            lv_obj_add_event_cb(mode,[](lv_event_t *event){
                const bool focus=slot_of(event)!=0;close_quick_settings();set_view(ViewDashboard);
                deck_model_queue_line("{\"type\":\"view\",\"v\":4}");dashboard_set_focus(focus);
            },LV_EVENT_CLICKED,slot_data(i));
        }
        box(card,18,294,370,1,0,t.outline);
        label(card,"Device theme",408,24,374,&cc_b17,t.text);
        for(int i=0;i<KeyThemeCount;++i){
            const auto &choice=KeyThemes[i];
            auto *button=theme_buttons[i]=cc_large_button(card,408+(i%2)*190,61+(i/2)*86,182,75,choice.name,choice.tile,choice.text);
            box(button,12,32,10,10,5,choice.accent);
            lv_obj_add_event_cb(button,[](lv_event_t *event){
                const int next=slot_of(event);if(next==key_theme)return;
                key_theme=next;theme_to_save.store(next);build_keys();apply_dashboard_theme();restyle_views();
                close_quick_settings();open_quick_settings(nullptr);
            },LV_EVENT_CLICKED,slot_data(i));
        }
        box(card,408,322,374,1,0,t.outline);
        auto *about_button=cc_large_button(card,408,346,374,75,"About device  >",t.pressed,t.text);
        lv_obj_add_event_cb(about_button,[](lv_event_t *){close_quick_settings();open_about(nullptr);},LV_EVENT_CLICKED,nullptr);
        auto *hint=label(card,"Swipe up to return",18,448,764,&cc_r15,view_muted());lv_obj_set_style_text_align(hint,LV_TEXT_ALIGN_CENTER,0);
        // Preserve the same selected controls and persisted setting callbacks.
        for(int i=0;i<2;++i){
            auto *layout=quick_layout_buttons[i];bool active=classic_layout==(i==0);
            set_color(layout,LV_STYLE_BG_COLOR,active?t.accent:t.pressed);
            set_color(lv_obj_get_child(layout,0),LV_STYLE_TEXT_COLOR,active?t.background:t.text);
            auto *mode=quick_mode_buttons[i];active=dashboard_focus==(i!=0);
            set_color(mode,LV_STYLE_BG_COLOR,active?t.accent:t.pressed);
            set_color(lv_obj_get_child(mode,0),LV_STYLE_TEXT_COLOR,active?t.background:t.text);
        }
        for(int i=0;i<KeyThemeCount;++i){lv_obj_set_style_border_width(theme_buttons[i],i==key_theme?2:1,0);lv_obj_set_style_border_color(theme_buttons[i],lv_color_hex(i==key_theme?t.accent:KeyThemes[i].outline),0);}
        animate_navigation(card,[](void *obj,int32_t y){lv_obj_set_style_translate_y(static_cast<lv_obj_t*>(obj),y,0);},-20);
        return;
    }

    const int width=W, inset=sc(24);
    auto *card=quick_settings_card=box(quick_settings,0,0,width,sc(424),0,Card);
    lv_obj_set_clickable(card,true);
    lv_obj_set_style_border_width(card,1,0);
    lv_obj_set_style_border_side(card,LV_BORDER_SIDE_BOTTOM,0);
    lv_obj_set_style_border_color(card,lv_color_hex(Line),0);
    label(card,"Quick Settings",inset,sc(14),width-sc(90),&deck_manrope_bold_30,Text);
    auto *close=quick_settings_close=lv_button_create(card);
    flat(close,RailOn);
    lv_obj_set_pos(close,width-sc(60),sc(12));
    lv_obj_set_size(close,sc(42),sc(42));
    lv_obj_set_style_radius(close,LV_RADIUS_CIRCLE,0);
    glyph(close,"lc:e1b2",sc(21),sc(21),sc(22),Text);
    lv_obj_add_event_cb(close,[](lv_event_t *){close_quick_settings();},LV_EVENT_CLICKED,nullptr);

    glyph(card,"lc:e178",inset+sc(10),sc(82),sc(20),Soft);
    label(card,"Deck brightness",inset+sc(30),sc(69),width-sc(160),&deck_manrope_16,Text);
    lv_subject_set_int(brightness_subject,deck_model_brightness());
    auto *level=label(card,"",width-inset-sc(80),sc(69),sc(80),&deck_manrope_16,Text);
    lv_obj_set_style_text_align(level,LV_TEXT_ALIGN_RIGHT,0);
    lv_label_bind_text(level,brightness_subject,"%d%%");
    quick_settings_slider=make_brightness_slider(card,inset,sc(116),width-2*inset,sc(22),0xBBC3FF);
    label(card,"UI Themes",inset,sc(154),width-2*inset,&deck_manrope_16,Text);
    const int gap=sc(8), layout_width=(width-2*inset-gap)/2;
    for(int i=0;i<2;++i){
        auto *button=quick_layout_buttons[i]=quick_settings_button(card,inset+i*(layout_width+gap),sc(185),layout_width,i?"Vertical":"Classic");
        lv_obj_add_event_cb(button,[](lv_event_t *event){
            const bool classic=slot_of(event)==0;
            if(classic==classic_layout)return;
            close_quick_settings();
            select_dashboard_layout(classic);
        },LV_EVENT_CLICKED,slot_data(i));
    }
    label(card,"Dashboard mode",inset,sc(249),width-2*inset,&deck_manrope_16,Text);
    const int mode_width=(width-2*inset-gap)/2;
    for(int i=0;i<2;++i){
        auto *button=quick_mode_buttons[i]=quick_settings_button(card,inset+i*(mode_width+gap),sc(280),mode_width,i?"Focus":"Everyday");
        lv_obj_add_event_cb(button,[](lv_event_t *event){
            const bool focus=lv_event_get_user_data(event)!=nullptr;
            close_quick_settings();
            set_view(ViewDashboard);
            deck_model_queue_line("{\"type\":\"view\",\"v\":4}");
            dashboard_set_focus(focus);
        },LV_EVENT_CLICKED,i?card:nullptr);
    }
    label(card,"Device theme",inset,sc(334),width-2*inset,&deck_manrope_16,Text);
    const int theme_width=(width-2*inset-(KeyThemeCount-1)*gap)/KeyThemeCount;
    for(int i=0;i<KeyThemeCount;++i){
        const auto &theme=KeyThemes[i];
        auto *button=theme_buttons[i]=quick_settings_button(card,inset+i*(theme_width+gap),sc(365),theme_width,theme.name);
        lv_obj_set_style_bg_color(button,lv_color_hex(theme.tile),0);
        lv_obj_set_style_text_color(lv_obj_get_child(button,0),lv_color_hex(theme.text),0);
        lv_obj_add_event_cb(button,[](lv_event_t *event){
            const int next=static_cast<int>(reinterpret_cast<intptr_t>(lv_event_get_user_data(event)));
            if(next==key_theme)return;
            key_theme=next;
            theme_to_save.store(next);
            build_keys();
            apply_dashboard_theme();
            apply_quick_settings_theme();
        },LV_EVENT_CLICKED,reinterpret_cast<void*>(static_cast<intptr_t>(i)));
    }
    apply_quick_settings_theme();
    animate_navigation(card,[](void *obj,int32_t y){
        lv_obj_set_style_translate_y(static_cast<lv_obj_t*>(obj),y,0);
    },-sc(18));
}
void open_about(lv_event_t *) {
    if(about||quick_settings||deck_model_locked())return;
    about=lv_obj_create(screen);flat(about,Bg);lv_obj_set_style_bg_opa(about,LV_OPA_70,0);lv_obj_set_pos(about,0,0);lv_obj_set_size(about,W,H);
    lv_obj_add_event_cb(about,about_tapped,LV_EVENT_CLICKED,nullptr);
    if(command_screen()){
        const auto &t=current_theme();
        lv_obj_set_style_bg_color(about,lv_color_hex(t.background),0);lv_obj_set_style_bg_opa(about,LV_OPA_COVER,0);
        label(about,"DESKTOP COMMAND CENTER",26,209,440,&cc_b15,view_muted());
        auto *title=label(about,"BATDECK",26,233,210,&cc_b31,t.accent);
        lv_obj_set_style_transform_scale(title,365,0);lv_obj_set_style_transform_pivot_x(title,0,0);lv_obj_set_style_transform_pivot_y(title,0,0);
        char version[sizeof(firmware_version)+sizeof("Tessera firmware ")-1];snprintf(version,sizeof(version),"Tessera firmware %s",firmware_version);
        label(about,version,26,292,418,&cc_r17,view_muted());
        box(about,467,203,1,135,0,t.outline);
        label(about,"Host",489,214,66,&cc_b17,view_muted());
        auto *link=label(about,"",557,214,216,&cc_b17,t.accent);
        lv_obj_set_style_text_align(link,LV_TEXT_ALIGN_RIGHT,0);lv_obj_bind_int(link,link_subject,show_link);
        box(about,489,252,284,1,0,t.outline);
        label(about,"Brightness",489,266,160,&cc_b17,view_muted());
        lv_subject_set_int(brightness_subject,deck_model_brightness());
        auto *level=label(about,"",678,266,95,&cc_b17,t.text);
        lv_obj_set_style_text_align(level,LV_TEXT_ALIGN_RIGHT,0);lv_label_bind_text(level,brightness_subject,"%d%%");
        about_slider=make_brightness_slider(about,489,304,284,13,t.accent);
        auto *hint=label(about,"Swipe up to return",18,H-34,W-36,&cc_r15,view_muted());lv_obj_set_style_text_align(hint,LV_TEXT_ALIGN_CENTER,0);
        return;
    }
    const int CardW=sc(460),left=sc(28);
    auto *card=box(about,Rail+sc(16),sc(16),CardW,sc(300),sc(22),Card);lv_obj_set_clickable(card,true);
    lv_obj_set_style_border_width(card,2,0);lv_obj_set_style_border_color(card,lv_color_hex(Line),0);
    label(card,"Tessera",left,sc(24),CardW-2*left,fit(&fq_font_dejavu_bold_28),Text);
    char version[48];snprintf(version,sizeof(version),"Firmware %s",firmware_version);
    label(card,version,left,sc(70),CardW-2*left,fit(&fq_font_dejavu_20),Soft);
    lv_obj_bind_int(label(card,"",left,sc(102),CardW-2*left,fit(&fq_font_dejavu_20),Accent),link_subject,show_link);
    /* The slider and the percentage share one subject: a drag updates the number with no code of ours. */
    lv_subject_set_int(brightness_subject,deck_model_brightness());
    label(card,"Brightness",left,sc(166),CardW-sc(160),fit(&fq_font_dejavu_20),Soft);
    auto *level=label(card,"",CardW-sc(128),sc(166),sc(100),fit(&fq_font_dejavu_20),Text);lv_obj_set_style_text_align(level,LV_TEXT_ALIGN_RIGHT,0);
    lv_label_bind_text(level,brightness_subject,"%d %%");
    about_slider=make_brightness_slider(card,sc(40),sc(224),CardW-sc(80),sc(20),Accent);
}

/* ---- Panel lock: the logo turns into a lock badge; holding it LockHoldMs unlocks and tells the host. ---- */
lv_obj_t *logo=nullptr,*lock_badge=nullptr,*lock_ring=nullptr;
uint32_t lock_pressed_at=0;
void lock_touched(lv_event_t *) {lock_pressed_at=millis();}
void update_lock() {
    const int locked=deck_model_locked()?1:0;
    const bool just_locked=locked&&lv_subject_get_int(lock_subject)!=1;
    if(just_locked){close_about();close_quick_settings();}
    if(quick_settings_handle)lv_obj_set_hidden(quick_settings_handle,locked);
    if(command_rail)lv_obj_set_hidden(command_rail,locked||classic_layout);
    if(rail_items)lv_obj_set_hidden(lv_obj_get_parent(rail_items),!locked);
    lv_subject_set_int(lock_subject,locked);  /* the logo and the lock badge follow */
    if(lock_overlay){
        lv_obj_set_hidden(lock_overlay,!locked);
        if(locked){if(just_locked)lv_obj_move_foreground(lock_overlay);const auto &t=current_theme();set_color(lock_overlay,LV_STYLE_BG_COLOR,t.background);
            set_color(lock_badge,LV_STYLE_BG_COLOR,t.tile);set_color(lock_badge,LV_STYLE_BORDER_COLOR,t.accent);
            set_color(lock_icon,LV_STYLE_TEXT_COLOR,t.accent);set_color(lock_title,LV_STYLE_TEXT_COLOR,t.text);set_color(lock_hint,LV_STYLE_TEXT_COLOR,view_muted());
            lv_obj_set_style_arc_color(lock_ring,lv_color_hex(t.outline),LV_PART_MAIN);lv_obj_set_style_arc_color(lock_ring,lv_color_hex(t.accent),LV_PART_INDICATOR);}
    }
    const bool holding=locked&&lv_obj_has_state(lock_badge,LV_STATE_PRESSED);
    const uint32_t held=holding?millis()-lock_pressed_at:0;
    lv_arc_set_value(lock_ring,static_cast<int32_t>(held>=LockHoldMs?100:held*100/LockHoldMs));
    if(held<LockHoldMs)return;
    deck_model_set_locked(false);deck_model_queue_line("{\"type\":\"unlocked\"}");
    for(auto *indev=lv_indev_get_next(nullptr);indev;indev=lv_indev_get_next(indev))lv_indev_wait_release(indev);  /* the same touch must not tap what shows next */
}

const char *show_weather_icon(lv_obj_t *icon, const char *line) {
    static const struct {const char *word,*icon;uint32_t color;} Icons[]={{"thunder","lc:e08c",Purple},{"hail","lc:e08b",Text},
        {"snow","lc:e090",Text},{"drizzle","lc:e08a",Cyan},{"rain","lc:e08e",Cyan},{"shower","lc:e08e",Cyan},
        {"fog","lc:e214",Soft},{"overcast","lc:e088",Soft},{"cloudy night","lc:e215",Text},{"night","lc:e11e",Text},{"cloud","lc:e216",Amber},{"clear","lc:e178",Amber}};
    char lower[DECK_AMBIENT_MAX+1];size_t n=0;
    for(;n<DECK_AMBIENT_MAX&&line[n];++n)lower[n]=static_cast<char>(tolower(static_cast<unsigned char>(line[n])));
    lower[n]='\0';
    if(char *city=strstr(lower," - "))*city='\0';  /* "12 C, Light rain - Oslo": the place is not the weather */
    char packed[5]{};const char *shown="";
    for(const auto& item:Icons)if(strstr(lower,item.word)&&deck_lucide_glyph(item.icon,packed)){set_color(icon,LV_STYLE_TEXT_COLOR,item.color);shown=item.icon;break;}
    if(strcmp(lv_label_get_text(icon),packed))lv_label_set_text(icon,packed);
    lv_obj_set_hidden(icon,!packed[0]);
    return shown;
}

// Shared compact dashboard media timeline. The host reports whole seconds;
 // interpolate briefly from the last new sample, never beyond the duration.
struct MediaSeek {
    int position=0,duration=0;
    uint32_t at=0,anchor_ms=0;
    bool playing=false;
    char title[257]{},artist[193]{};
    void sample(const deck_dashboard_t &data,uint32_t now){
        const int length=LV_MAX(0,data.duration);
        const int pos=LV_CLAMP(0,data.position,length);
        const bool play=data.playing&&data.title[0]&&length>0;
        const bool same_track=length==duration&&!strcmp(title,data.title)&&!strcmp(artist,data.artist);
        if(pos!=position||!same_track||playing!=play){
            const uint32_t reported=static_cast<uint32_t>(pos)*1000;
            const uint32_t previous=position_ms(now);
            // A normal next-second report can lag our estimate by rounding or transport jitter.
            // Keep continuity for small forward corrections; backward seeks, major jumps,
            // track changes and pause/resume always re-anchor to the real host sample.
            const bool continuation=same_track&&playing&&play&&pos>position&&pos-position<=2&&
                previous>=reported&&previous-reported<=1200;
            anchor_ms=continuation?previous:reported;
            position=pos;duration=length;playing=play;at=now;
            snprintf(title,sizeof(title),"%s",data.title);snprintf(artist,sizeof(artist),"%s",data.artist);
        }
    }
    uint32_t position_ms(uint32_t now)const{
        const uint32_t limit=static_cast<uint32_t>(duration)*1000;
        const uint32_t elapsed=playing?LV_MIN(now-at,1500U):0;
        return LV_MIN(limit,LV_MIN(static_cast<uint32_t>(position)*1000+(playing?1500U:0U),anchor_ms+elapsed));
    }
    bool running()const{return playing&&duration>0&&position<duration;}
};
bool media_seek_visible(lv_obj_t *menu){
    return view==ViewDashboard&&!dashboard_focus&&!deck_model_locked()&&!deck_model_dimmed()&&
        deck_model_screen()==DECK_SCREEN_DECK&&!quick_settings&&!about&&(!menu||!lv_dropdown_is_open(menu));
}
// Comet is a decorative sweep; the actual filled seekbar is independent.
 // Both dashboard layouts retain six lightweight segments, created only once.
struct SeekFx {lv_obj_t *container=nullptr;lv_obj_t *parts[6]{};};
SeekFx media_fx[2]{};
lv_obj_t *media_seek_glint(lv_obj_t *parent,int x,int y){
    auto *glint=clear_box(parent,x-10,y-8,1,24);
    lv_obj_set_hidden(glint,true);
    SeekFx *fx=!media_fx[0].container?&media_fx[0]:&media_fx[1];fx->container=glint;
    for(auto &part:fx->parts){
        part=box(glint,0,8,4,8,3,current_theme().text);
        lv_obj_set_style_bg_opa(part,LV_OPA_TRANSP,0);
        lv_obj_set_hidden(part,true);
    }
    return glint;
}
void seek_fx_paint(lv_obj_t *glint,lv_obj_t *bar,int fill,uint32_t now){
    SeekFx *fx=media_fx[0].container==glint?&media_fx[0]:&media_fx[1];
    const int w=lv_obj_get_width(bar);
    const int gx=lv_obj_get_x(bar)-10,gy=lv_obj_get_y(bar)-7;
    if(lv_obj_get_x(glint)!=gx||lv_obj_get_y(glint)!=gy)lv_obj_set_pos(glint,gx,gy);
    if(lv_obj_get_width(glint)!=w+20)lv_obj_set_size(glint,w+20,24);
    const auto &theme=current_theme();
    const int head=(w+80)*(now%2400)/2400;
    constexpr int lengths[]={12,15,20,13,9,7};
    constexpr int offsets[]={76,64,49,29,16,7};
    constexpr lv_opa_t alpha[]={18,36,66,98,145,190};
    for(int i=0;i<6;++i){
        auto *part=fx->parts[i];
        int left=head-offsets[i],right=left+lengths[i];
        left=LV_MAX(0,left);right=LV_MIN(w,right);
        if(right<=left){if(!lv_obj_is_hidden(part))lv_obj_set_hidden(part,true);continue;}
        const bool filled=left<fill;
        const int x=10+left,segment_w=right-left;
        const lv_opa_t opacity=filled?static_cast<lv_opa_t>(alpha[i]*3/4):alpha[i];
        if(lv_obj_get_x(part)!=x)lv_obj_set_x(part,x);
        if(lv_obj_get_width(part)!=segment_w)lv_obj_set_width(part,segment_w);
        if(lv_obj_get_style_bg_opa(part,LV_PART_MAIN)!=opacity)lv_obj_set_style_bg_opa(part,opacity,0);
        set_color(part,LV_STYLE_BG_COLOR,filled?theme.text:theme.accent);
        if(lv_obj_is_hidden(part))lv_obj_set_hidden(part,false);
    }
    lv_obj_invalidate(glint);
}
void paint_media_seek(MediaSeek &state,lv_obj_t *bar,lv_obj_t *elapsed,lv_obj_t *glint,lv_obj_t *menu){
    if(!bar||!glint)return;
    const bool visible=media_seek_visible(menu)&&state.duration>0;
    const uint32_t now=millis(),position=state.position_ms(now);
    if(visible){
        const int value=static_cast<int>(static_cast<uint64_t>(position)*10000/(static_cast<uint32_t>(state.duration)*1000));
        if(lv_bar_get_value(bar)!=value)lv_bar_set_value(bar,value,LV_ANIM_OFF);
        char text[16];const auto seconds=position/1000;snprintf(text,sizeof(text),"%u:%02u",static_cast<unsigned>(seconds/60),static_cast<unsigned>(seconds%60));
        if(strcmp(lv_label_get_text(elapsed),text))lv_label_set_text(elapsed,text);
    }
    const int width=lv_obj_get_width(bar);
    const int fill=state.duration>0?static_cast<int>(static_cast<uint64_t>(position)*width/(static_cast<uint32_t>(state.duration)*1000)):0;
    const bool animate=visible&&deck_model_host_linked(HostTimeoutMs)&&state.running()&&position<static_cast<uint32_t>(state.duration)*1000&&width>6;
    if(lv_obj_is_hidden(glint)==animate)lv_obj_set_hidden(glint,!animate);
    if(animate)seek_fx_paint(glint,bar,fill,now);
}
void media_stat_unit(lv_obj_t *number,lv_obj_t *unit,int x,int cell,const char *value){
    lv_point_t size{};
    lv_text_get_size(&size,value,lv_obj_get_style_text_font(number,LV_PART_MAIN),lv_obj_get_style_text_letter_space(number,LV_PART_MAIN),0,LV_COORD_MAX,LV_TEXT_FLAG_EXPAND);
    const int offset=LV_MIN(cell-24,size.x+5);
    lv_obj_set_x(unit,x+offset);lv_obj_set_width(unit,cell-offset);
}

namespace vertical_dashboard {
#include "dashboard.inc"
}
namespace classic_dashboard {
#include "dashboard_classic.inc"
}
struct DashboardLayout {
    lv_obj_t *root=nullptr;
    lv_obj_t *clock=nullptr;
    lv_obj_t *controls[12]{};
};
DashboardLayout dashboard_layouts[2];

void build_dashboard() {
    if(classic_layout)classic_dashboard::build_dashboard();
    else vertical_dashboard::build_dashboard();
    auto &layout=dashboard_layouts[classic_layout];
    layout.root=views[ViewDashboard];
    layout.clock=dashboard_clock_card;
    memcpy(layout.controls,dashboard_controls,sizeof(dashboard_controls));
}
void dashboard_set_focus(bool focus) {
    if(classic_layout)classic_dashboard::dashboard_set_focus(focus);
    else vertical_dashboard::dashboard_set_focus(focus);
}
void apply_dashboard_theme() {
    if(classic_layout)classic_dashboard::apply_dashboard_theme();
    else vertical_dashboard::apply_dashboard_theme();
}
void update_dashboard() {
    if(classic_layout)classic_dashboard::update_dashboard();
    else vertical_dashboard::update_dashboard();
}

void refresh_page_footer(){
    if(!page_footer)return;
    const auto &t=current_theme();const int width=lv_obj_get_style_width(page_footer,LV_PART_MAIN);
    const int count=LV_MAX(1,page_total.load()),selected=LV_CLAMP(0,page_position.load(),count-1);
    lv_obj_set_hidden(footer_prev,true);lv_obj_set_hidden(footer_next,true);
    for(auto *tab:page_tabs)if(tab)lv_obj_set_hidden(tab,true);
    char position[96];snprintf(position,sizeof(position),"%.45s  /  Page %d of %d",lv_label_get_text(page_label),selected+1,count);
    lv_label_set_text(footer_position,position);lv_obj_set_width(footer_position,LV_SIZE_CONTENT);
    lv_obj_update_layout(footer_position);set_color(footer_position,LV_STYLE_TEXT_COLOR,view_muted());lv_obj_set_hidden(footer_position,false);
    const int shown=LV_MIN(count,12),active=LV_MIN(selected,shown-1),dots_w=shown*10+8;
    const int words_w=LV_MIN(lv_obj_get_width(footer_position),width-dots_w-16);
    lv_obj_set_width(footer_position,words_w);const int start=(width-words_w-16-dots_w)/2;
    lv_obj_set_pos(footer_position,start,10);
    int x=start+words_w+16;
    for(int i=0;i<12;++i){
        auto *dot=footer_dots[i];if(!dot)continue;
        lv_obj_set_hidden(dot,i>=shown);if(i>=shown)continue;
        const int dw=i==active?15:5;lv_obj_set_pos(dot,x,17);lv_obj_set_width(dot,dw);
        set_color(dot,LV_STYLE_BG_COLOR,i==active?t.accent:t.outline);x+=dw+5;
    }

}
void build_page_footer(){
    if(!command_screen())return;
    const auto &t=current_theme();page_footer=clear_box(views[ViewKeys],14,H-58,W-28,44);
    footer_prev=cc_large_button(page_footer,0,0,44,44,"<",t.pressed,t.accent);
    footer_next=cc_large_button(page_footer,W-72,0,44,44,">",t.pressed,t.accent);
    for(int i=0;i<2;++i){
        auto *b=i?footer_next:footer_prev;
        lv_obj_add_event_cb(b,[](lv_event_t *event){
            if(deck_model_locked()||!deck_model_host_linked(HostTimeoutMs))return;
            deck_model_queue_line(slot_of(event)?"{\"type\":\"nav\",\"do\":\"next\"}":"{\"type\":\"nav\",\"do\":\"prev\"}");
        },LV_EVENT_CLICKED,slot_data(i));
    }
    footer_position=label(page_footer,"",56,10,W-140,&cc_b13,view_muted());lv_obj_set_style_text_align(footer_position,LV_TEXT_ALIGN_CENTER,0);
    for(int i=0;i<12;++i)footer_dots[i]=box(page_footer,0,17,5,5,3,t.outline);
    for(int i=0;i<DECK_RAIL_MAX;++i){
        page_tabs[i]=cc_large_button(page_footer,56,0,90,44,"",t.tile,t.text);
        lv_obj_set_hidden(page_tabs[i],true);
        lv_obj_add_event_cb(page_tabs[i],[](lv_event_t *event){
            if(deck_model_locked()||!deck_model_host_linked(HostTimeoutMs))return;
            int n=0;auto context=deck_model_context();
            for(int i=0;i<rail_count;++i)if(rail_list[i].kind==4&&!strcmp(rail_list[i].profile,context.profile)){
                if(n++!=slot_of(event))continue;
                char line[40];snprintf(line,sizeof(line),"{\"type\":\"rail\",\"i\":%d}",i);deck_model_queue_line(line);return;
            }
        },LV_EVENT_CLICKED,slot_data(i));
    }
}
void position_page_dots(int height) {
    const int top=classic_layout?0:Top+HeadH;
    const int bottom=classic_layout?H:H-Top;
    lv_obj_set_pos(page_dots,classic_layout?W-16:W-25,(top+bottom-height)/2);
}
void layout_keys() {
    if(command_screen()){
        auto *root=views[ViewKeys];const int left=classic_layout?0:75,width=W-left;
        lv_obj_set_x(root,left);lv_obj_set_width(root,width);
        lv_obj_set_pos(keys_area,14,12);lv_obj_set_size(keys_area,width-28,H-63);
        lv_obj_set_hidden(page_label,true);lv_obj_set_hidden(profile_label,true);
        lv_obj_set_hidden(keys_back,true);lv_obj_set_hidden(keys_home,true);
        lv_obj_set_pos(keys_home,width-58,12);lv_obj_set_pos(keys_back,14,12);
        if(page_footer){lv_obj_set_pos(page_footer,14,H-48);lv_obj_set_width(page_footer,width-28);}
        if(view_separators[ViewKeys])lv_obj_set_hidden(view_separators[ViewKeys],true);
        page_motion_targets[ViewKeys]=page_footer;if(page_dots)lv_obj_set_hidden(page_dots,true);
        refresh_page_footer();return;
    }
    const int edge=sc(6),gutter=sc(22);
    auto *root=views[ViewKeys];
    lv_obj_set_x(root,classic_layout?0:Rail);
    lv_obj_set_width(root,classic_layout?W:W-Rail);
    lv_obj_set_pos(keys_area,classic_layout?edge:sc(10),classic_layout?edge:sc(64));
    lv_obj_set_size(keys_area,classic_layout?W-gutter-edge:W-Rail-sc(33),classic_layout?H-2*edge:H-sc(74));
    lv_obj_set_hidden(page_label,classic_layout);
    lv_obj_set_hidden(keys_back,classic_layout);
    lv_obj_set_hidden(keys_home,classic_layout);
    page_motion_targets[ViewKeys]=classic_layout?page_dots:page_label;
    position_page_dots(LV_MIN(12,page_total.load())*22);
}
void layout_content_views(){
    if(!command_screen())return;
    const int left=classic_layout?0:75,width=W-left;
    for(int i=0;i<ViewDashboard;++i){
        auto *root=views[i];lv_obj_set_pos(root,left,0);lv_obj_set_size(root,width,H);
        lv_obj_set_style_bg_opa(root,LV_OPA_COVER,0);set_color(root,LV_STYLE_BG_COLOR,current_theme().background);
        if(view_headers[i])lv_obj_set_width(view_headers[i],width-135);
        if(view_subheads[i])lv_obj_set_width(view_subheads[i],width-135);
        if(view_separators[i])lv_obj_set_width(view_separators[i],width-28);
        if(view_home[i])lv_obj_set_pos(view_home[i],width-58,12);
        if(view_back[i])lv_obj_set_pos(view_back[i],14,12);
        for(auto *item:{view_headers[i],view_subheads[i],view_separators[i],view_home[i],view_back[i]})if(item)lv_obj_set_hidden(item,true);
    }
    for(auto *area:{agents_area,mixer_area,stats_area})if(area){lv_obj_set_pos(area,14,14);lv_obj_set_size(area,width-28,H-28);}
    if(mixer_area)lv_obj_set_layout(mixer_area,LV_LAYOUT_NONE);
    if(mixer_area&&fader_count)build_faders();
    if(agents_area){agents_dirty=true;build_agents();}
    if(stats_area){stat_count=-1;sync_stats();}
}
void restyle_views(){
    if(!command_screen())return;
    const auto &t=current_theme();
    for(int i=0;i<ViewDashboard;++i){
        set_color(views[i],LV_STYLE_BG_COLOR,t.background);
        if(view_headers[i])set_color(view_headers[i],LV_STYLE_TEXT_COLOR,t.text);
        if(view_subheads[i])set_color(view_subheads[i],LV_STYLE_TEXT_COLOR,view_muted());
        if(view_separators[i])set_color(view_separators[i],LV_STYLE_BG_COLOR,t.outline);
        for(auto *b:{view_home[i],view_back[i]})if(b){set_color(b,LV_STYLE_BG_COLOR,t.background);set_color(b,LV_STYLE_BORDER_COLOR,t.outline);set_color(lv_obj_get_child(b,0),LV_STYLE_TEXT_COLOR,t.accent);}
    }
    refresh_command_rail();refresh_page_footer();if(mixer_area)build_faders();agents_dirty=true;if(agents_area)build_agents();stat_count=-1;if(stats_area)sync_stats();
}
void select_dashboard_layout(bool classic) {
    const bool focus=dashboard_focus;
    lv_obj_set_hidden(views[ViewDashboard],true);
    classic_layout=classic;
    for(int i=ViewKeys+1;i<ViewDashboard;++i)lv_obj_set_x(views[i],classic?Rail/2:Rail);
    if(command_screen())layout_content_views();
    layout_keys();
    build_keys();
    auto &layout=dashboard_layouts[classic];
    const int left=classic?0:Rail;
    if(layout.root){
        views[ViewDashboard]=layout.root;
        dashboard_clock_card=layout.clock;
        memcpy(dashboard_controls,layout.controls,sizeof(dashboard_controls));
    }else{
        memset(dashboard_controls,0,sizeof(dashboard_controls));
        views[ViewDashboard]=clear_box(screen,left,0,W-left,H);
        build_dashboard();
        if(quick_settings_handle)lv_obj_move_foreground(quick_settings_handle);
    }
    page_motion_targets[ViewDashboard]=dashboard_clock_card;
    set_view(ViewDashboard);
    dashboard_set_focus(focus);
    apply_dashboard_theme();
    if(classic)classic_dashboard::dashboard_poll_at=0;
    else vertical_dashboard::dashboard_poll_at=0;
    update_dashboard();
    deck_model_queue_line("{\"type\":\"view\",\"v\":4}");
    layout_to_save.store(classic?1:0);
}

void refresh_command_rail() {
    if(!command_rail)return;
    lv_obj_set_hidden(command_rail,deck_model_locked()||classic_layout);
    const auto &theme=KeyThemes[key_theme];
    lv_obj_set_style_bg_color(command_rail,lv_color_hex(theme.background),0);
    if(command_screen())set_color(lv_obj_get_child(command_rail,0),LV_STYLE_TEXT_COLOR,theme.accent);
    const int selected=view==ViewDashboard?(dashboard_focus?1:0):
        view==ViewKeys?2:view==ViewMixer?3:view==ViewStatus?4:-1;
    for(int i=0;i<6;++i){
        lv_obj_set_style_bg_color(command_buttons[i],lv_color_hex(i==selected?(command_screen()?theme.accent:theme.pressed):theme.background),0);
        if(command_screen()){
            for(uint32_t j=0;j<lv_obj_get_child_count(command_buttons[i]);++j)set_color(lv_obj_get_child(command_buttons[i],j),LV_STYLE_TEXT_COLOR,i==selected?theme.background:view_muted());
            if(i==5)lv_obj_set_hidden(command_buttons[i],true);
            if(i==0)lv_obj_set_hidden(command_buttons[i],view!=ViewDashboard);
        }
        lv_obj_set_style_border_width(command_buttons[i],i==selected?1:0,0);
        lv_obj_set_style_border_color(command_buttons[i],lv_color_hex(theme.outline),0);
    }
}

void build_command_rail() {
    command_rail=box(screen,0,0,Rail,H,0,RailBg);
    if(command_screen())label(command_rail,"BATDECK",9,17,58,&cc_b11,current_theme().accent);
    else glyph(command_rail,"lc:e0a9",Rail/2,27,20,Muted);
    const char *icons[]={"lc:e0f5","lc:e1e0","lc:e0e9","lc:e162","lc:e038","lc:e29a"};
    const char *fallback[]={"Home","Focus","Keys","Mix","Stats","Setup"};
    for(int i=0;i<6;++i){
        auto *button=command_buttons[i]=lv_button_create(command_rail);
        if(i==4)lv_obj_set_hidden(button,true);
        flat(button,RailBg);
        lv_obj_set_pos(button,(Rail-48)/2,i==5?H-72:68+i*64);
        lv_obj_set_size(button,48,48);
        lv_obj_set_style_radius(button,12,0);
        if(!glyph(button,icons[i],24,24,24,Text)){
            auto *caption=label(button,i==5?LV_SYMBOL_SETTINGS:fallback[i],0,0,48,&fq_font_dejavu_16,Text);
            lv_obj_set_style_text_align(caption,LV_TEXT_ALIGN_CENTER,0);
            lv_obj_center(caption);
        }
        if(command_screen()){
            lv_obj_set_pos(button,7,i==5?H-78:56+i*72);lv_obj_set_size(button,61,65);lv_obj_set_style_radius(button,8,0);
            auto *icon=lv_obj_get_child(button,0);
            if(icon){lv_obj_set_x(icon,30-30);lv_obj_set_y(icon,22-deck_lucide_60.line_height/2);}
            auto *caption=label(button,fallback[i],0,43,61,&cc_b11,view_muted());lv_obj_set_style_text_align(caption,LV_TEXT_ALIGN_CENTER,0);
        }
        lv_obj_add_event_cb(button,[](lv_event_t *event){
            if(deck_model_locked())return;
            const int destination=slot_of(event);
            if(destination==5){open_quick_settings(event);return;}
            if(destination==2){
                if(deck_model_host_linked(HostTimeoutMs))
                    deck_model_queue_line("{\"type\":\"nav\",\"do\":\"shortcuts\"}");
                return;
            }
            if(destination==4&&view!=ViewStatus)previous_view=view;
            const int next=destination<2?ViewDashboard:destination==3?ViewMixer:ViewStatus;
            set_view(next);
            if(next==ViewDashboard)dashboard_set_focus(destination==1);
            char line[40];
            snprintf(line,sizeof(line),"{\"type\":\"view\",\"v\":%d}",next);
            deck_model_queue_line(line);
        },LV_EVENT_CLICKED,slot_data(i));
    }
    refresh_command_rail();
}

void update_link() {
    const int linked=deck_model_host_linked(HostTimeoutMs)?1:0;
    if(offline_screen)update_standalone(linked);
    if(linked==lv_subject_get_int(link_subject))return;
    lv_subject_set_int(link_subject,linked);  /* the rail's NO PC, the About line, the offline cards and the dimming follow */
    if(linked){agents_dirty=true;sync_stats();return;}
    for(auto *summary:{agents_summary,stats_summary}){lv_label_set_text(summary,"PC not connected");lv_obj_set_style_text_color(summary,lv_color_hex(Amber),0);}
}
/* Title on the left, a one-line summary on the right. */
lv_obj_t *head(lv_obj_t *parent,const char *title,lv_obj_t **summary) {
    if(command_screen()){
        const auto &t=current_theme();
        int i=0;while(i<ViewCount&&views[i]!=parent)++i;
        auto *name=label(parent,title,70,12,W-205,&cc_b24,t.text);
        *summary=label(parent,"",71,39,W-205,&cc_r11,view_muted());
        if(i<ViewCount){view_headers[i]=name;view_subheads[i]=*summary;view_separators[i]=box(parent,14,64,W-(classic_layout?0:75)-28,1,0,t.outline);}
        return name;
    }
    auto *name=label(parent,title,64,14,W-128,&fq_font_dejavu_bold_24,Text);
    lv_obj_set_style_text_align(name,LV_TEXT_ALIGN_CENTER,0);
    *summary=label(parent,"",Pad+ContentW/2,0,ContentW/2,fit(&fq_font_dejavu_20),Muted);
    lv_obj_set_y(*summary,Top-sc(2)+ascent(name)-ascent(*summary));  /* on the title's baseline */
    lv_obj_set_style_text_align(*summary,LV_TEXT_ALIGN_RIGHT,0);
    lv_obj_set_hidden(*summary,true);
    return name;
}
uint32_t mix(uint32_t from,uint32_t to,float t) {
    auto channel=[&](int shift){return static_cast<uint32_t>(((from>>shift)&0xFF)+(static_cast<int>((to>>shift)&0xFF)-static_cast<int>((from>>shift)&0xFF))*t+.5f)&0xFF;};
    return channel(16)<<16|channel(8)<<8|channel(0);
}
/* The BATDECK mark is a continuous left spine and two keycap lobes.
 * Keep its normalized 128-unit geometry identical to host/brand_icon.py and the editor SVG. */
void make_brand_mark(lv_obj_t *parent,int x,int y,int side,uint32_t bg,uint32_t edge,uint32_t ink) {
    auto unit=[&](int n){return (n*side+64)/128;};
    auto *tile=box(parent,x,y,side,side,unit(26),bg);
    lv_obj_set_style_border_color(tile,lv_color_hex(edge),0);
    lv_obj_set_style_border_width(tile,LV_MAX(1,unit(2)),0);
    box(tile,unit(24),unit(24),unit(25),unit(80),unit(7),ink);
    box(tile,unit(55),unit(24),unit(49),unit(36),unit(9),ink);
    box(tile,unit(55),unit(68),unit(49),unit(36),unit(9),ink);
}
void make_logo(lv_obj_t *parent,int x,int y) {
    const auto &t=current_theme();
    make_brand_mark(parent,x,y,sc(46),t.tile,t.outline,t.accent);
}

/* ---- Ambient clock, date and host weather ---- */
lv_obj_t *ambient,*ambient_clock,*ambient_date,*ambient_line,*ambient_icon;
lv_obj_t *ambient_day=nullptr,*ambient_meridiem=nullptr,*ambient_rule=nullptr,*ambient_brand=nullptr,*ambient_hint=nullptr;
const char *weather_shown="";  /* the icon on the clock now, for the tests */
/* The host sends words ("12 C, Light rain - Oslo"), not a code: the first word that matches picks the icon.
 * Precipitation goes before cloud, so "Rain showers" is rain and "Snow showers" is snow; the host adds "night"
 * after sunset at the place, so a clear night shows the moon. */
char ambient_time[12]="";uint32_t ambient_seen=0;
void draw_big_clock(const char *text,const char *meridiem) {
    if(command_screen()&&ambient_meridiem){
        vertical_dashboard::dashboard_text(ambient_clock,text);vertical_dashboard::dashboard_text(ambient_meridiem,meridiem);return;
    }
    char reading[20];snprintf(reading,sizeof(reading),"%s%s%s",text,*meridiem?" ":"",meridiem);
    vertical_dashboard::dashboard_text(ambient_clock,reading);
}
lv_obj_t *boot=nullptr;  /* the boot screen, while it plays */
void show_ambient(bool on) {
    if(!ambient||on==(deck_model_screen()==DECK_SCREEN_AMBIENT))return;
    confirm_stop();
    deck_model_set_screen(on?DECK_SCREEN_AMBIENT:DECK_SCREEN_DECK);
    if(on){close_quick_settings();ambient_time[0]='\0';ambient_seen=0;}
    if(!boot && desk.linked)lv_screen_load(on?ambient:screen);
}
void ambient_touched(lv_event_t *) {
    if(deck_model_screen()!=DECK_SCREEN_AMBIENT)return;
    show_ambient(false);deck_model_note_touch_return();deck_model_request_wake();
}
void build_ambient() {
    ambient=lv_obj_create(nullptr);flat(ambient,0x1E1F20);
    if(command_screen()){
        const auto &t=current_theme();set_color(ambient,LV_STYLE_BG_COLOR,t.background);
        ambient_brand=label(ambient,"BATDECK / AMBIENT",29,28,440,&cc_b15,view_muted());
        ambient_clock=label(ambient,"",29,179,350,&cc_mono73,t.text);
        lv_obj_set_style_transform_scale(ambient_clock,420,0);lv_obj_set_style_transform_pivot_x(ambient_clock,0,0);lv_obj_set_style_transform_pivot_y(ambient_clock,0,0);
        ambient_meridiem=label(ambient,"",33,307,160,&cc_b17,view_muted());
        ambient_rule=box(ambient,555,181,1,119,0,t.outline);
        ambient_day=label(ambient,"",579,184,192,&cc_b24,t.text);
        ambient_date=label(ambient,"",579,220,192,&cc_r17,view_muted());
        ambient_icon=label(ambient,"",579,255,60,&deck_lucide_60,t.accent);
        lv_obj_set_style_transform_scale(ambient_icon,75,0);lv_obj_set_style_transform_pivot_x(ambient_icon,0,0);lv_obj_set_style_transform_pivot_y(ambient_icon,0,0);
        ambient_line=label(ambient,"",605,259,168,&cc_r17,t.accent);
        ambient_hint=label(ambient,"Tap to return",29,H-38,W-58,&cc_r15,view_muted());lv_obj_set_style_text_align(ambient_hint,LV_TEXT_ALIGN_CENTER,0);
        lv_obj_add_event_cb(ambient,ambient_touched,LV_EVENT_PRESSED,nullptr);return;
    }
    const int width=W-sc(112);
    auto *card=box(ambient,sc(56),H/2-sc(170),width,sc(340),sc(28),0x2B2D30);
    auto *clock_face=clear_box(card,0,sc(35),width,sc(128));
    ambient_clock=label(clock_face,"",0,0,width/2,&lv_font_montserrat_48,Text);
    lv_obj_set_style_text_align(ambient_clock,LV_TEXT_ALIGN_CENTER,0);
    lv_obj_set_style_transform_scale(ambient_clock,512,0);
    lv_obj_set_style_transform_pivot_x(ambient_clock,width/4,0);
    lv_obj_set_x(ambient_clock,width/4);
    ambient_date=label(card,"",0,sc(153),width,fit(&fq_font_dejavu_bold_28),Text);
    lv_obj_set_style_text_align(ambient_date,LV_TEXT_ALIGN_CENTER,0);
    auto *row=clear_box(card,sc(20),sc(212),width-sc(40),LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(row,LV_FLEX_FLOW_ROW);lv_obj_set_flex_align(row,LV_FLEX_ALIGN_CENTER,LV_FLEX_ALIGN_CENTER,LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(row,sc(16),0);
    ambient_icon=label(row,"",0,0,60,&deck_lucide_60,Soft);lv_obj_set_style_text_align(ambient_icon,LV_TEXT_ALIGN_CENTER,0);lv_obj_set_hidden(ambient_icon,true);
    ambient_line=label(row,"",0,0,LV_SIZE_CONTENT,fit(&fq_font_dejavu_28),Soft);lv_obj_set_style_max_width(ambient_line,W-sc(200),0);
    lv_label_set_long_mode(ambient_line,LV_LABEL_LONG_WRAP);  /* a long weather line wraps */
    lv_obj_add_event_cb(ambient,ambient_touched,LV_EVENT_PRESSED,nullptr);
}
void update_ambient() {
    const int request=deck_model_take_screen_request();
    if(request==DECK_SCREEN_AMBIENT)show_ambient(true);else if(request==DECK_SCREEN_DECK)show_ambient(false);
    if(deck_model_screen()!=DECK_SCREEN_AMBIENT)return;
    const char *now=time_service_time_text();
    char shown[sizeof(ambient_time)];snprintf(shown,sizeof(shown),"%s%s",now,time_service_meridiem());  /* "12:00" AM and PM differ */
    if(strcmp(shown,ambient_time)){
        snprintf(ambient_time,sizeof(ambient_time),"%s",shown);draw_big_clock(now,time_service_meridiem());
        if(command_screen()&&ambient_day){
            char date[64];snprintf(date,sizeof(date),"%.63s",time_service_date_text());
            char *space=strchr(date,' ');if(space){*space='\0';lv_label_set_text(ambient_day,date);lv_label_set_text(ambient_date,space+1);}
            else{lv_label_set_text(ambient_day,date);lv_label_set_text(ambient_date,"");}
            const auto &t=current_theme();set_color(ambient,LV_STYLE_BG_COLOR,t.background);set_color(ambient_clock,LV_STYLE_TEXT_COLOR,t.text);set_color(ambient_day,LV_STYLE_TEXT_COLOR,t.text);
            set_color(ambient_date,LV_STYLE_TEXT_COLOR,view_muted());set_color(ambient_meridiem,LV_STYLE_TEXT_COLOR,view_muted());set_color(ambient_rule,LV_STYLE_BG_COLOR,t.outline);
            set_color(ambient_icon,LV_STYLE_TEXT_COLOR,t.accent);set_color(ambient_line,LV_STYLE_TEXT_COLOR,t.accent);set_color(ambient_brand,LV_STYLE_TEXT_COLOR,view_muted());set_color(ambient_hint,LV_STYLE_TEXT_COLOR,view_muted());
        }else lv_label_set_text(ambient_date,time_service_date_text());
    }
    /* One version read before the copy: a line that lands after it bumps the version again and is drawn next tick. */
    const uint32_t version=deck_model_ambient_version();
    if(ambient_seen!=version){char line[DECK_AMBIENT_MAX+1];deck_model_ambient(line,sizeof(line));
        if(command_screen()&&ambient_day){int temp=0;char reading[24];if(sscanf(line,"%d C",&temp)==1)snprintf(reading,sizeof(reading),"%d\xC2\xB0""C",temp);else snprintf(reading,sizeof(reading),"%.23s",line);lv_label_set_text(ambient_line,reading);}
        else lv_label_set_text(ambient_line,line);
        weather_shown=show_weather_icon(ambient_icon,line);ambient_seen=version;}
}

/* ---- BATDECK boot: match the persisted theme, draw once and hand off promptly.
 * This replaces the 1.4s per-frame tile reveal with a 650ms static splash.
 * The ready deck/ambient/offline handoff and pending notices are unchanged. ---- */
constexpr uint32_t BootEndMs=650;
void boot_done(lv_timer_t *) {
    if(!boot)return;
    auto *old=boot;boot=nullptr;
    lv_screen_load(!desk.linked ? offline_screen : deck_model_screen()==DECK_SCREEN_AMBIENT?ambient:screen);
    lv_obj_delete_async(old);
}

/* ---- Notice: a short message from the host (AD_NOTIFY) on the top layer, over whichever screen shows. Only the banner
 * takes touches, and a tap on it closes it. A new message replaces the one on show; one that arrives while the boot
 * screen plays waits for it to end. ---- */
constexpr uint32_t NoticeColors[]={Cyan,Accent,Amber,Red};  /* info, ok, warn, error */
lv_obj_t *notice=nullptr;uint32_t notice_until=0;
void close_notice() {if(notice)lv_obj_delete(notice);notice=nullptr;}
void notice_tapped(lv_event_t *) {if(notice)lv_obj_delete_async(notice);notice=nullptr;}  /* not inside its own event */
void show_notice(const char *text,int level,int seconds) {
    close_notice();
    /* inset: above and below the text, so one line stays over the header and leaves the keys clear */
    const int width=sc(680),inset=sc(14),side=sc(18),border=2,mark=sc(6),text_x=side+mark+sc(16),text_w=width-2*border-text_x-side;
    const lv_font_t *font=fit(&fq_font_dejavu_24);const int line=lv_font_get_line_height(font);
    notice=box(lv_layer_top(),(W-width)/2,sc(8),width,line,sc(16),Card);lv_obj_set_clickable(notice,true);
    lv_obj_set_style_border_width(notice,border,0);lv_obj_set_style_border_color(notice,lv_color_hex(Line),0);
    /* The text is the host's: set as it is, never formatted. One or two lines; a longer one ends in dots. */
    auto *words=label(notice,text,text_x,inset,text_w,font,Text);
    lv_label_set_long_mode(words,LV_LABEL_LONG_WRAP);lv_obj_set_height(words,LV_SIZE_CONTENT);lv_obj_update_layout(words);
    const int text_h=LV_MIN(lv_obj_get_height(words),2*line);
    if(lv_obj_get_height(words)>text_h){lv_label_set_long_mode(words,LV_LABEL_LONG_DOT);lv_obj_set_height(words,text_h);}
    lv_obj_set_height(notice,text_h+2*inset+2*border);
    box(notice,side,inset,mark,text_h,mark/2,NoticeColors[level>=0&&level<4?level:0]);  /* the level's colored edge */
    lv_obj_add_event_cb(notice,notice_tapped,LV_EVENT_CLICKED,nullptr);
    notice_until=millis()+static_cast<uint32_t>(seconds)*1000;
}
void update_notice() {
    if(notice&&static_cast<int32_t>(millis()-notice_until)>=0)close_notice();
    char text[DECK_NOTICE_MAX+1];int level=0,seconds=0;
    if(!boot&&deck_model_take_notice(text,sizeof(text),&level,&seconds))show_notice(text,level,seconds);
}

int view_before_question=-1;  /* the screen a permission question took the panel away from */
bool question_waiting() {
    deck_agent_t list[DECK_AGENTS_MAX];const int count=deck_model_agents(list,DECK_AGENTS_MAX);
    for(int i=0;i<count;++i)if(list[i].state==DECK_AGENT_WAITING&&list[i].asks)return true;
    return false;
}
#include "standalone.inc"

void update(lv_timer_t*) {
    update_link();
    if (!desk.linked) {cancel_page_slide();return;}
    static int drawn_count=-1,drawn_selection=-1;
    static int animated_view=-1,animated_selection=-1;
    const int count=LV_MIN(12,page_total.load());
    const int selected=LV_MIN(count-1,page_position.load());
#if LV_USE_SNAPSHOT
    const bool same_keys=can_page_slide()&&view==ViewKeys&&animated_view==ViewKeys&&animated_selection>=0;
    if(!can_page_slide())cancel_page_slide();
    if(page_slide_pending&&millis()-page_slide_pending_at>180){page_slide_release();free_page_snapshot(page_slide_pending);page_slide_pending_view=-1;}
    if(same_keys&&!page_slide_pending&&(button_version!=deck_model_buttons_version()||selected!=animated_selection)){
        remember_page_for_slide(view);
        if(selected==animated_selection&&page_slide_hint&&millis()-page_slide_hint_at<800)hold_outgoing_frame(view);
    }
#endif
    if(page_dots&&(count!=drawn_count||selected!=drawn_selection)){
        refresh_page_footer();
        lv_obj_set_height(page_dots,count*22);position_page_dots(count*22);
        for(int i=0;i<12;++i){lv_obj_set_hidden(page_dot_items[i],i>=count);
            const int height=i==selected?17:5;lv_obj_set_height(page_dot_items[i],height);
            lv_obj_set_y(page_dot_items[i],i*22+(22-height)/2);
            set_color(page_dot_items[i],LV_STYLE_BG_COLOR,i==selected?Text:Dim);}
        drawn_count=count;
        drawn_selection=selected;
    }
    if(button_version!=deck_model_buttons_version())build_keys();
    else {
        /* Compare the insert generation, not the count: a full cache evicts one image per insert. */
        if(image_missing&&deck_image_generation()!=image_generation)fill_images();
        if(live_version!=deck_model_live_version())update_live();
    }
    if(context_version!=deck_model_context_version())update_context();
    if(rail_version!=deck_model_rail_version()){build_rail();refresh_page_footer();}
    if(agents_dirty||agents_version!=deck_model_agents_version()){
        if(view==ViewAgents)build_agents();
        else if(agents_dot!=deck_model_agents_version()){agents_dot=deck_model_agents_version();update_rail_dot();}
    }
    int wanted=deck_model_take_view_request();
    /* Folder navigation sends AD_VIEW keys after the context. Keep the new
     * native dashboard visible for the dedicated Status destination. */
    if(wanted>=0){if(wanted==ViewAgents&&view!=ViewAgents)view_before_question=view;set_view(wanted);}
    bool slid=false;
    // Update the incoming mixer/dashboard before taking its frozen frame.
    if(faders_version!=deck_model_faders_version())sync_faders();
    if(view==ViewDashboard)update_dashboard();
#if LV_USE_SNAPSHOT
    const bool view_changed=animated_view>=0&&view!=animated_view;
    if((view_changed||(same_keys&&view==ViewKeys&&selected!=animated_selection))&&page_slide_pending){
        const int inferred=count>1&&selected==(animated_selection+1)%count?1:count>1&&animated_selection==(selected+1)%count?-1:selected==animated_selection?(view==ViewDashboard?-1:1):selected>=animated_selection?1:-1;
        const int direction=page_slide_hint&&millis()-page_slide_hint_at<800?page_slide_hint:inferred;
        page_slide_hint=0;
        slid=start_page_slide(view,direction);
    }
#endif
    if(auto *target=page_motion_targets[view];!slid&&target&&animated_view>=0){
        if(view!=animated_view&&(view==ViewStatus||animated_view==ViewStatus)){
            animate_navigation(target,[](void *obj,int32_t x){
                lv_obj_set_style_translate_x(static_cast<lv_obj_t*>(obj),x,0);
            },view==ViewStatus?24:-24);
        }else if(view!=animated_view||(view==ViewKeys&&selected!=animated_selection)){
            animate_navigation(target,[](void *obj,int32_t y){
                lv_obj_set_style_translate_y(static_cast<lv_obj_t*>(obj),y,0);
            },selected>=animated_selection?22:-22);
        }
    }
    animated_view=view;
    animated_selection=selected;
    if(view_before_question>=0&&view!=ViewAgents)view_before_question=-1;  /* you left the agents screen yourself */
    if(view_before_question>=0&&agents_version==deck_model_agents_version()&&!question_waiting()){
        if(view==ViewAgents)set_view(view_before_question);  /* answered or gone: back to the screen you had */
        view_before_question=-1;
    }
    for(auto& hold:fader_hold)if(hold&&static_cast<int32_t>(millis()-hold)>=0)hold=0;
    if(stats_version!=deck_model_stats_version())sync_stats();
    const bool keys_seen=view==ViewKeys&&deck_model_screen()==DECK_SCREEN_DECK&&!deck_model_dimmed();
    if(keys_seen)for(auto& image:images)if(image.image&&image.image->frames.size()>1&&static_cast<int32_t>(millis()-image.due)>=0){image.frame=(image.frame+1)%image.image->frames.size();image_frame(image);}
    int id=0;deck_feedback_t result;
    while(deck_model_take_feedback(&id,&result)){
        if(id<1||id>DECK_MAX_BUTTONS)continue;
        awaiting[id]=false;if(stale[id]){stale[id]=false;continue;}
        for(int i=0;i<DECK_MAX_BUTTONS;++i)if(ids[i]==id&&keys[i])flash(i,result==DECK_FEEDBACK_ALERT?AlertBg:OkBg,500);
    }
    for(int i=0;i<DECK_MAX_BUTTONS;++i)if(flash_until[i]&&keys[i]&&static_cast<int32_t>(millis()-flash_until[i])>=0){lv_anim_delete(keys[i],pulse_opa);lv_obj_set_style_bg_opa(keys[i],LV_OPA_COVER,0);lv_obj_set_style_bg_color(keys[i],lv_color_hex(base_bg[i]),0);flash_until[i]=0;}
    confirm_tick();
    update_lock();
    update_ambient();
    update_notice();
    /* Runs every 40 ms: only touch the label when the minute changed. */
    const char *clock_now=time_service_time_text();
    if(strcmp(lv_label_get_text(clock_label),clock_now))lv_label_set_text(clock_label,clock_now);
}
}

extern "C" bool ui_standalone_sleep(void) { return standalone_sleep.load(); }

extern "C" void ui_init(void) {
    W=lv_display_get_horizontal_resolution(nullptr);H=lv_display_get_vertical_resolution(nullptr);
    scale=LV_MIN(W/1024.f,H/600.f);small=scale<.9f;
    Rail=64;Pad=12;Top=12;HeadH=56;RailTop=sc(84);RailPitch=sc(60);ContentW=W-Rail-2*Pad-12;
    FaderGap=sc(18);FaderW=(ContentW-4*FaderGap)/5;TrackW=sc(110);TrackH=H-2*Top-sc(216);
    StatGap=10;StatW=(ContentW-StatGap)/2;StatH=(H-2*Top-HeadH-StatGap)/2;
    if(command_screen()){Rail=75;ContentW=W-Rail-28;}
    init_styles();
    lv_style_init(&dashboard_surface_style);
    link_subject=lv_subject_create(LV_SUBJECT_TYPE_INT);lv_subject_set_int(link_subject,-1);
    lock_subject=lv_subject_create(LV_SUBJECT_TYPE_INT);
    brightness_subject=lv_subject_create(LV_SUBJECT_TYPE_INT);
    screen=lv_obj_create(nullptr);flat(screen,Bg);
    for(int i=0;i<ViewCount;++i)views[i]=clear_box(screen,classic_layout?Rail/2:Rail,0,W-Rail,H);
    if(classic_layout){
        lv_obj_set_x(views[ViewDashboard],0);
        lv_obj_set_width(views[ViewDashboard],W);
    }
    /* Keys */
    page_label=head(views[ViewKeys],"Main",&profile_label);
    page_motion_targets[ViewKeys]=page_label;
    keys_area=clear_box(views[ViewKeys],sc(10),sc(64),W-Rail-sc(33),H-sc(74));
    /* Swipes end here (keys bubble them up); clickable so a swipe may start between keys too. */
    lv_obj_set_clickable(keys_area,true);lv_obj_set_gesture_bubble(keys_area,false);
#ifndef CONFIG_TESSERA_BOARD_P4_WAVESHARE43
    lv_obj_add_event_cb(keys_area,swipe,LV_EVENT_GESTURE,nullptr);
#endif
#ifdef CONFIG_TESSERA_BOARD_P4_WAVESHARE43
    /* Handle touch gestures at the input device so key children cannot absorb
     * Back. CPU frame rotation can reduce sample speed: allow slower swipes. */
    for(auto *input=lv_indev_get_next(nullptr);input;input=lv_indev_get_next(input)) {
        if(lv_indev_get_type(input)!=LV_INDEV_TYPE_POINTER)continue;
        lv_indev_set_gesture_min_distance(input,40);
        lv_indev_set_gesture_min_velocity(input,1);
        lv_indev_add_event_cb(input,[](lv_event_t *){lv_point_t p;lv_indev_get_point(lv_indev_active(),&p);navigation_begin(p,lv_indev_get_active_obj());},LV_EVENT_PRESSED,nullptr);
        if(command_screen()&&!wake_pointer.original){
            wake_pointer.original=lv_indev_get_read_cb(input);
            if(wake_pointer.original)lv_indev_set_read_cb(input,wake_pointer_read);
        }
        lv_indev_add_event_cb(input,[](lv_event_t *event){
            swipe(event);
        },LV_EVENT_GESTURE,nullptr);
        // A drag can travel too little for page navigation and still be too far to count as a tap.
        for(auto code:{LV_EVENT_SHORT_CLICKED,LV_EVENT_CLICKED})
            lv_indev_add_event_cb(input,[](lv_event_t *){
                if(navigation_start_x<0||navigation_started_on_slider||navigation_started_in_output_menu)return;
                auto *indev=lv_indev_active();lv_point_t point;lv_indev_get_point(indev,&point);
                if(LV_MAX(LV_ABS(point.x-navigation_start_x),LV_ABS(point.y-navigation_start_y))>=sc(18))
                    lv_indev_stop_processing(indev);
            },code,nullptr);
    }
#endif
    /* Agents */
    page_motion_targets[ViewAgents]=head(views[ViewAgents],"Agents",&agents_summary);
    agents_area=clear_box(views[ViewAgents],Pad,Top+HeadH,ContentW,H-Top-HeadH);
    /* Mixer title in compact Command Center. */
    if(command_screen()){lv_obj_t *sub=nullptr;head(views[ViewMixer],"Audio mixer",&sub);lv_label_set_text(sub,"LIVE AUDIO / MASTER & APPS");}
    /* Mixer: no heading, the faders take the whole height */
    mixer_area=clear_box(views[ViewMixer],Pad,Top+HeadH,ContentW,H-2*Top-HeadH);
    lv_obj_set_gesture_bubble(views[ViewMixer],false);
    lv_obj_set_flex_flow(mixer_area,LV_FLEX_FLOW_ROW);lv_obj_set_style_pad_column(mixer_area,FaderGap,0);
    /* Status: four cards to a row (4 x StatW and 3 gaps fit ContentW), the rest wrap below */
    page_motion_targets[ViewStatus]=head(views[ViewStatus],"This PC",&stats_summary);
    lv_obj_set_gesture_bubble(views[ViewStatus],false);
    stats_area=clear_box(views[ViewStatus],Pad,Top+HeadH,ContentW,H-2*Top-HeadH);
    lv_obj_set_flex_flow(stats_area,LV_FLEX_FLOW_ROW_WRAP);lv_obj_set_style_pad_column(stats_area,StatGap,0);lv_obj_set_style_pad_row(stats_area,StatGap,0);
    lv_obj_set_scrollable(stats_area,true);
    lv_obj_set_scroll_dir(stats_area,LV_DIR_VER);
    /* Rail */
    auto *rail=box(screen,0,0,Rail,H,0,RailBg);
    logo=clear_box(rail,0,sc(8),Rail,sc(68));make_logo(logo,(Rail-sc(46))/2,sc(12));lv_obj_set_clickable(logo,true);
    lv_obj_add_event_cb(logo,open_about,LV_EVENT_LONG_PRESSED,nullptr);
    const int side=sc(54);
    lock_badge=lv_button_create(rail);flat(lock_badge,RailOn);lv_obj_set_pos(lock_badge,sc(15),sc(14));lv_obj_set_size(lock_badge,side,side);
    lv_obj_set_style_radius(lock_badge,side/2,0);lv_obj_add_event_cb(lock_badge,lock_touched,LV_EVENT_PRESSED,nullptr);
    if(!glyph(lock_badge,"lc:e10b",side/2,side/2,sc(26),Amber)){auto *mark=label(lock_badge,"L",0,sc(15),side,&fq_font_dejavu_bold_20,Amber);lv_obj_set_style_text_align(mark,LV_TEXT_ALIGN_CENTER,0);}
    lock_ring=make_ring(lock_badge,side,sc(3),Amber,Accent,0);
    lv_obj_bind_bool(logo,lock_subject,lv_obj_set_hidden);
    lv_obj_bind_int(lock_badge,lock_subject,[](lv_obj_t *badge,int32_t locked){lv_obj_set_hidden(badge,locked!=1);});
    rail_items=clear_box(rail,0,0,Rail,H);
    /* Bold 20 is too wide for a narrower rail. */
    link_label=label(rail,"NO PC",0,H-sc(74),Rail,small?&fq_font_dejavu_16:&fq_font_dejavu_bold_20,Amber);lv_obj_set_style_text_align(link_label,LV_TEXT_ALIGN_CENTER,0);
    lv_obj_bind_int(link_label,link_subject,hide_when_linked);
    clock_label=label(rail,"--:--",0,H-sc(44),Rail,fit(&fq_font_dejavu_20),Soft);lv_obj_set_style_text_align(clock_label,LV_TEXT_ALIGN_CENTER,0);
    for(lv_indev_t *indev=lv_indev_get_next(nullptr);indev;indev=lv_indev_get_next(indev))lv_indev_add_event_cb(indev,wake_touch,LV_EVENT_PRESSED,nullptr);
    build_ambient();build_dashboard();
    page_motion_targets[ViewDashboard]=dashboard_clock_card;
    page_dots=clear_box(screen,W-25,Top+HeadH,18,120);
    for(int i=0;i<12;++i)page_dot_items[i]=box(page_dots,6,i*22+8,5,5,3,Dim);
    for(int index=0;index<ViewCount;++index){
        if(index==ViewDashboard||(index==ViewMixer&&!command_screen()))continue;
        auto *home=lv_button_create(views[index]);flat(home,RailBg);lv_obj_set_pos(home,W-Rail-56,6);lv_obj_set_size(home,44,44);
        glyph(home,"lc:e0f5",22,22,24,Text);
        lv_obj_add_event_cb(home,[](lv_event_t *){deck_model_queue_line("{\"type\":\"nav\",\"do\":\"home\"}");set_view(ViewDashboard);},LV_EVENT_CLICKED,nullptr);
        {auto *back=lv_button_create(views[index]);flat(back,RailBg);lv_obj_set_pos(back,12,6);lv_obj_set_size(back,44,44);
            if(index==ViewKeys)keys_back=back;
            auto *caption=label(back,LV_SYMBOL_LEFT,0,0,44,&lv_font_montserrat_24,Text);lv_obj_set_style_text_align(caption,LV_TEXT_ALIGN_CENTER,0);lv_obj_center(caption);lv_obj_add_event_cb(back,header_back,LV_EVENT_CLICKED,nullptr);}
        if(index==ViewKeys)keys_home=home;
        if(command_screen()){
            view_home[index]=home;view_back[index]=lv_obj_get_child(views[index],lv_obj_get_child_count(views[index])-1);
            const auto &t=current_theme();
            for(auto *b:{view_home[index],view_back[index]}){cc_border(b,t.outline);set_color(b,LV_STYLE_BG_COLOR,t.background);set_color(lv_obj_get_child(b,0),LV_STYLE_TEXT_COLOR,t.accent);}
        }
    }
    if(command_screen())layout_content_views();
    build_page_footer();build_command_rail();
    build_standalone();
    quick_settings_handle=clear_box(screen,(W-sc(72))/2,0,sc(72),sc(24));
    lv_obj_set_clickable(quick_settings_handle,true);
    auto *settings_grab=box(quick_settings_handle,sc(17),sc(5),sc(38),sc(4),sc(2),Dim);
    if(W==800&&H==480)lv_obj_set_hidden(settings_grab,true); // no visual grab in Command Center; hit region and swipe remain.
    lv_obj_add_event_cb(quick_settings_handle,open_quick_settings,LV_EVENT_CLICKED,nullptr);
    if(command_screen()){
        const auto &t=current_theme();
        lock_overlay=box(screen,0,0,W,H,0,t.background);lv_obj_set_clickable(lock_overlay,true);
        lock_badge=lv_button_create(lock_overlay);flat(lock_badge,t.tile);lv_obj_set_pos(lock_badge,193,157);lv_obj_set_size(lock_badge,166,166);
        lv_obj_set_style_radius(lock_badge,LV_RADIUS_CIRCLE,0);lv_obj_set_style_border_width(lock_badge,4,0);
        lv_obj_set_style_border_color(lock_badge,lv_color_hex(t.accent),0);
        lock_icon=glyph(lock_badge,"lc:e10b",83,83,64,t.accent);
        lv_obj_add_event_cb(lock_badge,lock_touched,LV_EVENT_PRESSED,nullptr);
        lock_ring=make_ring(lock_badge,158,4,t.outline,t.accent,0);lv_obj_set_pos(lock_ring,0,0);
        lock_title=label(lock_overlay,"Deck locked.",399,199,365,&cc_b31,t.text);
        label(lock_overlay,"SECURITY / TOUCH LOCK",400,174,365,&cc_b15,view_muted());
        lock_hint=label(lock_overlay,"Press and hold to unlock",400,249,365,&cc_r17,view_muted());
        lv_obj_set_hidden(lock_overlay,true);
    }
    layout_keys();build_keys();build_rail();update_context();build_agents();sync_faders();sync_stats();set_view(ViewDashboard);
    for(auto *area:{agents_area,mixer_area,stats_area})add_offline_card(area);
    update_link();
    lv_screen_load(desk.linked ? screen : offline_screen);
    update(nullptr);lv_timer_create(update,40,nullptr);
}
/* Names are user text: a quote or backslash must not break the JSON of the status line. */
static void json_escape(const char *in,char *out,size_t size) {
    size_t n=0;
    for(;*in&&n+2<size;++in){if(*in=='"'||*in=='\\')out[n++]='\\';out[n++]=*in;}
    out[n]='\0';
}
extern "C" int ui_debug_visible_text(char *out,size_t size) {
    if(!out||!size)return -1;
    const auto context=deck_model_context();
    char profile[2*sizeof(context.profile)],page[2*sizeof(context.page)];
    json_escape(context.profile,profile,sizeof(profile));json_escape(context.page,page,sizeof(page));
    const int n=snprintf(out,size,"{\"screen\":\"%s\",\"view\":\"%s\",\"mode\":\"%s\",\"layout\":\"%s\",\"buttons\":%d,\"profile\":\"%s\",\"page\":\"%s\",\"canBack\":%s,\"pc\":%s,\"weather\":\"%s\"}",
                         deck_model_screen()==DECK_SCREEN_AMBIENT?"ambient":"deck",ViewNames[view],dashboard_focus?"focus":"everyday",classic_layout?"classic":"vertical",deck_model_button_count(),profile,page,context.can_go_back?"true":"false",link_subject&&lv_subject_get_int(link_subject)==1?"true":"false",weather_shown);
    return n>0&&n<static_cast<int>(size)?0:-1;
}
extern "C" void ui_set_firmware_version(const char *version) {
    if(version)snprintf(firmware_version,sizeof(firmware_version),"%s",version);
}
extern "C" void ui_boot_start(void) {
    if(!screen||boot)return;
    const auto &t=current_theme();  /* restored from NVS before ui_init() */
    boot=lv_obj_create(nullptr);flat(boot,t.background);
    const int side=sc(142);
    make_brand_mark(boot,(W-side)/2,H/2-sc(162),side,t.tile,t.outline,t.accent);
    auto *word=label(boot,"BATDECK",0,H/2-sc(1),W,&cc_b31,t.text);
    lv_obj_set_style_text_letter_space(word,sc(5),0);
    lv_obj_set_style_text_align(word,LV_TEXT_ALIGN_CENTER,0);
    auto *detail=label(boot,"COMMAND CENTER",0,H/2+sc(53),W,&cc_b13,view_muted());
    lv_obj_set_style_text_letter_space(detail,sc(3),0);
    lv_obj_set_style_text_align(detail,LV_TEXT_ALIGN_CENTER,0);
    if(isdigit(static_cast<unsigned char>(firmware_version[0]))) {
        char text[40];snprintf(text,sizeof(text),"v%s",firmware_version);
        auto *version=label(boot,text,0,H-sc(44),W,&cc_r12,view_muted());
        lv_obj_set_style_text_align(version,LV_TEXT_ALIGN_CENTER,0);
    }
    lv_screen_load(boot);
    auto *timer=lv_timer_create(boot_done,BootEndMs,nullptr);
    if(timer)lv_timer_set_repeat_count(timer,1);
    else boot_done(nullptr); // an allocation failure must never strand the splash
}
/* Shows one of the four screens (keys, agents, mixer, status); used by the tests. */
extern "C" void ui_show_view(int index) {if(screen)set_view(index);}
extern "C" void ui_set_page_position(int index,int count) {page_position=index;page_total=count;}
extern "C" void ui_restore_key_theme(int theme) {
    if(theme>=0&&theme<KeyThemeCount)key_theme=theme;
}
extern "C" int ui_take_key_theme_to_save(void) {return theme_to_save.exchange(-1);}

extern "C" void ui_restore_layout(int classic) {classic_layout=classic==1;}
extern "C" int ui_take_layout_to_save(void) {return layout_to_save.exchange(-1);}


