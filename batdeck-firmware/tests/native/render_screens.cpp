// Draws screens with the real panel UI. tools/render_screens.py writes the manifest this reads.
// Each manifest line is tab separated: "image id crc path" or "screen out-file json-file profile page back(0/1)".
// TESSERA_SCREEN=800x480 draws another screen size (default 1024x600).
#include <lvgl.h>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <sstream>
#include <string>
#include <vector>
#include "cJSON.h"
#include "deck_images.h"
#include "deck_model.h"
#include "ui/ui.h"

static uint32_t tick = 10000;
static std::vector<uint8_t> pixels;
static int width = 1024, height = 600;
uint32_t millis() { return tick; }
extern "C" int64_t esp_timer_get_time() { return static_cast<int64_t>(tick) * 1000; }
extern "C" const char* time_service_time_text() { return "14:32"; }
extern "C" const char* time_service_date_text() { return "Tue 20 Oct 2026"; }
extern "C" const char* time_service_meridiem() { return ""; }

static void flush(lv_display_t* display, const lv_area_t* area, uint8_t* data) {
    const auto* source = reinterpret_cast<const uint32_t*>(data);
    int offset = 0;
    for (int y = area->y1; y <= area->y2; ++y)
        for (int x = area->x1; x <= area->x2; ++x) {
            const uint32_t value = source[offset++];
            uint8_t* to = &pixels[(static_cast<size_t>(y) * width + x) * 3];
            to[0] = (value >> 16) & 255; to[1] = (value >> 8) & 255; to[2] = value & 255;
        }
    lv_display_flush_ready(display);
}

static void updates() {
    for (int i = 0; i < 6; ++i) { lv_timer_handler(); tick += 40; lv_tick_inc(40); }
    lv_refr_now(nullptr);
}

static std::string read_file(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
}

static bool upload(const std::string& id, const std::string& crc, const std::string& blob) {
    std::string reply;
    deck_image_command(("AD_IMG_BEGIN " + id + " " + std::to_string(blob.size()) + " " + crc).c_str(), reply);
    for (size_t at = 0; at < blob.size(); at += 160) {
        std::string hexed;
        for (size_t i = at; i < blob.size() && i < at + 160; ++i) {
            char two[3];
            snprintf(two, sizeof(two), "%02x", static_cast<uint8_t>(blob[i]));
            hexed += two;
        }
        deck_image_command(("AD_IMG_DATA " + std::to_string(at) + " " + hexed).c_str(), reply);
    }
    reply.clear();
    deck_image_command("AD_IMG_END", reply);
    return reply == "AD_IMG_END OK " + id;
}

static bool show(const std::string& json, const std::string& profile, const std::string& page, bool back) {
    static deck_button_t buttons[DECK_MAX_BUTTONS];
    int count = 0;
    memset(buttons, 0, sizeof(buttons));
    if (!deck_model_buttons_from_json(json.c_str(), buttons, DECK_MAX_BUTTONS, &count)) return false;
    if (!deck_model_replace_buttons(buttons, count)) return false;
    deck_model_set_context(profile.c_str(), page.c_str(), back);
    return true;
}

static lv_point_t touch_at{};
static bool touching = false;

static void touch_read(lv_indev_t*, lv_indev_data_t* data) {
    data->point = touch_at;
    data->state = touching ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
}

static void preview_touch(int x0, int y0, int x1, int y1) {
    touching = true;
    for (int i = 0; i <= 10; ++i) {
        touch_at = {x0 + (x1 - x0) * i / 10, y0 + (y1 - y0) * i / 10};
        lv_timer_handler();
        tick += 40;
    }
    touching = false;
    updates();
}

static void save_frame(const std::string& path) {
    std::ofstream out(path, std::ios::binary);
    out << "P6\n" << width << " " << height << "\n255\n";
    out.write(reinterpret_cast<const char*>(pixels.data()), static_cast<std::streamsize>(pixels.size()));
}

static bool preview(const std::vector<std::string>& field) {
    const std::string& frame = field[1];
    cJSON* state = cJSON_Parse(read_file(field[2]).c_str());
    if (!cJSON_IsObject(state)) { cJSON_Delete(state); return false; }
    auto apply_dashboard = [&]() {
        char* json = cJSON_PrintUnformatted(state);
        if (json) { deck_model_dashboard_from_json(json); cJSON_free(json); }
        const auto* weather = cJSON_GetObjectItemCaseSensitive(state, "weather");
        if (cJSON_IsString(weather)) deck_model_set_ambient(weather->valuestring);
    };
    const auto* title = cJSON_GetObjectItemCaseSensitive(state, "title");
    const bool has_media = cJSON_IsString(title) && title->valuestring[0];
    apply_dashboard();
    if (char* stats = cJSON_PrintUnformatted(cJSON_GetObjectItemCaseSensitive(state, "status"))) {
        deck_model_stats_from_json(stats);
        cJSON_free(stats);
    }
    if (char* mixer = cJSON_PrintUnformatted(cJSON_GetObjectItemCaseSensitive(state, "mixer"))) {
        deck_model_faders_from_json(mixer);
        cJSON_free(mixer);
    }
    char pending[256];
    while (deck_model_take_line(pending, sizeof(pending))) {}
    const int view = std::stoi(field[3]);
    ui_show_view(view == 5 || view == 6 ? 4 : view);
    if (view == 5) deck_model_request_screen(DECK_SCREEN_AMBIENT);
    updates();
    updates();  // the dashboard refreshes every 250 ms
    if (view == 6) preview_touch(width * 8 / 10, 52, width * 6 / 10, 52);
    std::vector<std::string> events;
    if (field.size() == 8) {
        preview_touch(std::stoi(field[4]), std::stoi(field[5]), std::stoi(field[6]), std::stoi(field[7]));
        char line[256];
        while (deck_model_take_line(line, sizeof(line))) {
            cJSON* event = cJSON_Parse(line);
            if (!event) continue;
            events.emplace_back(line);
            const auto* type = cJSON_GetObjectItemCaseSensitive(event, "type");
            const auto* action = cJSON_GetObjectItemCaseSensitive(event, "do");
            if (cJSON_IsString(type)) {
                const std::string kind = type->valuestring;
                const std::string operation = cJSON_IsString(action) ? action->valuestring : "";
                if (kind == "fader") {
                    const auto* id = cJSON_GetObjectItemCaseSensitive(event, "id");
                    const auto* level = cJSON_GetObjectItemCaseSensitive(event, "level");
                    if (cJSON_IsString(id) && !strcmp(id->valuestring, "speaker") && cJSON_IsNumber(level))
                        cJSON_ReplaceItemInObjectCaseSensitive(state, "volume", cJSON_CreateNumber(level->valueint));
                } else if (kind == "dashboard-media" && operation == "playpause"
                           && has_media) {
                    const bool playing = cJSON_IsTrue(cJSON_GetObjectItemCaseSensitive(state, "playing"));
                    cJSON_ReplaceItemInObjectCaseSensitive(state, "playing", cJSON_CreateBool(!playing));
                } else if (kind == "nav") {
                    if (operation == "home") ui_show_view(4);
                    else if (operation == "shortcuts") ui_show_view(0);
                    else if (operation == "next") ui_show_view(view == 4 ? 0 : view == 0 ? 2 : 4);
                    else if (operation == "prev") ui_show_view(view == 4 ? 2 : view == 2 ? 0 : 4);
                }
            }
            cJSON_Delete(event);
        }
        apply_dashboard();
        // Give the dashboard time to reconcile its local slider hold against the simulated host response.
        for (int i = 0; i < 8; ++i) updates();
    }
    save_frame(frame);
    char visible[512];
    if (ui_debug_visible_text(visible, sizeof(visible)) != 0) { cJSON_Delete(state); return false; }
    std::ofstream result(frame + ".json");
    char* json = cJSON_PrintUnformatted(state);
    if (!json) { cJSON_Delete(state); return false; }
    result << "{\"visible\":" << visible << ",\"state\":" << json << ",\"events\":[";
    for (size_t i = 0; i < events.size(); ++i) result << (i ? "," : "") << events[i];
    result << "]}";
    cJSON_free(json);
    cJSON_Delete(state);
    return result.good();
}

int main(int argc, char** argv) {
    if (argc != 2) { fprintf(stderr, "usage: render_screens manifest\n"); return 2; }
    alignas(64) static uint32_t buffer[1024 * 600];
    if (const char* size = getenv("TESSERA_SCREEN")) {
        if (sscanf(size, "%dx%d", &width, &height) != 2 || width < 320 || height < 240 || width * height > 1024 * 600) {
            fprintf(stderr, "TESSERA_SCREEN must be WxH, at most 1024x600 pixels\n");
            return 2;
        }
    }
    lv_init();
    lv_tick_set_cb(millis);
    pixels.resize(static_cast<size_t>(width) * height * 3);
    auto* display = lv_display_create(width, height);
    lv_display_set_color_format(display, LV_COLOR_FORMAT_XRGB8888);
    lv_display_set_buffers(display, buffer, nullptr, static_cast<uint32_t>(width * height * 4), LV_DISPLAY_RENDER_MODE_FULL);
    lv_display_set_flush_cb(display, flush);
    lv_tick_inc(tick);
    deck_model_init();
    deck_model_note_host();
    auto* pointer = lv_indev_create();
    lv_indev_set_type(pointer, LV_INDEV_TYPE_POINTER);
    lv_indev_set_read_cb(pointer, touch_read);
    if (getenv("BATDECK_CLASSIC_LAYOUT")) ui_restore_layout(1);
    ui_init();

    if (getenv("BATDECK_TAP_FEEDBACK_TEST")) {
        auto frame=[](int ms){tick+=ms;deck_model_note_host();lv_timer_handler();lv_refr_now(nullptr);};
        if(!show(R"({"buttons":[{"id":1,"label":"Test A","icon":"lc:e13d"},{"id":2,"label":"Test B","icon":"lc:e13d"},{"id":5,"label":"Test C","icon":"lc:e13d"},{"id":6,"label":"Test D","icon":"lc:e13d"},{"id":9,"label":"Test E","icon":"lc:e13d"},{"id":10,"label":"Test F","icon":"lc:e13d"}]})","main","main",false))return 41;
        ui_set_page_position(1,6);deck_model_request_view(0);
        for(int i=0;i<12;++i)frame(40);
        auto tile_at=[](int x,int y){lv_point_t pt={x,y};auto* obj=lv_indev_search_obj(lv_screen_active(),&pt);
            while(obj&&!lv_obj_check_type(obj,&lv_button_class))obj=lv_obj_get_parent(obj);
            return obj;};
        const int x=280,y=335;
        auto* tile=tile_at(x,y);if(!tile){fprintf(stderr,"test tile not found\n");return 42;}
        auto style=[](lv_obj_t* obj){return lv_color_to_u32(lv_obj_get_style_bg_color(obj,LV_PART_MAIN));};
        const auto idle=style(tile);const auto opacity=lv_obj_get_style_bg_opa(tile,LV_PART_MAIN);
        const int last=deck_model_last_event_id();
        char line[256];while(deck_model_take_line(line,sizeof(line))){}
        touching=true;touch_at={x,y};for(int i=0;i<8;++i)frame(20);
        if(!lv_obj_has_state(tile,LV_STATE_PRESSED)){fprintf(stderr,"touch did not reach tile\n");return 43;}
        if(style(tile)!=idle||lv_obj_get_style_bg_opa(tile,LV_PART_MAIN)!=opacity||lv_obj_get_style_transform_width(tile,LV_PART_MAIN)!=0){
            fprintf(stderr,"tile visually changed before tap confirmation\n");return 44;}
        for(int i=1;i<=8;++i){touch_at={x,y-i*25};frame(20);}
        touching=false;frame(20);frame(40);frame(40);
        bool nav=false;while(deck_model_take_line(line,sizeof(line)))if(strstr(line,"\"do\":\"next\""))nav=true;
        if(!nav||deck_model_last_event_id()!=last||style(tile)!=idle||lv_obj_get_style_bg_opa(tile,LV_PART_MAIN)!=opacity){
            fprintf(stderr,"swipe triggered feedback or action\n");return 45;}
        // Reverse direction, starting on the top tile, and verify the same
        // no-action/no-feedback behavior for downward gestures.
        const int top=135;auto* top_tile=tile_at(x,top);
        if(!top_tile)return 48;
        const auto top_idle=style(top_tile);const auto top_opacity=lv_obj_get_style_bg_opa(top_tile,LV_PART_MAIN);
        touching=true;touch_at={x,top};for(int i=0;i<8;++i)frame(20);
        if(style(top_tile)!=top_idle||lv_obj_get_style_bg_opa(top_tile,LV_PART_MAIN)!=top_opacity)return 49;
        for(int i=1;i<=8;++i){touch_at={x,top+i*25};frame(20);}
        touching=false;frame(20);frame(40);frame(40);
        nav=false;while(deck_model_take_line(line,sizeof(line)))if(strstr(line,"\"do\":\"prev\""))nav=true;
        if(!nav||deck_model_last_event_id()!=last||style(top_tile)!=top_idle||lv_obj_get_style_bg_opa(top_tile,LV_PART_MAIN)!=top_opacity){
            fprintf(stderr,"downward swipe triggered feedback or action\n");return 50;}
        touching=true;touch_at={x,y};for(int i=0;i<8;++i)frame(20);
        if(style(tile)!=idle){fprintf(stderr,"tap highlighted before release\n");return 46;}
        touching=false;frame(20);frame(40);
        if(deck_model_last_event_id()!=last+1||style(tile)==idle){fprintf(stderr,"confirmed tap did not highlight/send one event\n");return 47;}
        puts("Both swipe directions leave tiles unchanged; confirmed tap highlights and sends exactly one event");
        return 0;
    }

    if (getenv("BATDECK_SLIDE_TEST")) {
        // Actual LVGL object tree: both complete RGB565 content images must
        // exist and move in opposite positions, then disappear on completion.
        auto frame = [](int ms) { tick+=ms; deck_model_note_host(); lv_timer_handler(); lv_refr_now(nullptr); };
        auto overlay = [&]() -> lv_obj_t* {
            auto* root=lv_screen_active();
            for(uint32_t i=0;i<lv_obj_get_child_count(root);++i){
                auto* view=lv_obj_get_child(root,i);
                if(lv_obj_is_hidden(view))continue;
                for(uint32_t j=0;j<lv_obj_get_child_count(view);++j){
                    auto* child=lv_obj_get_child(view,j);
                    if(lv_obj_get_height(child)!=height||lv_obj_get_child_count(child)<1||lv_obj_get_child_count(child)>2)continue;
                    auto* old=lv_obj_get_child(child,0);auto* next=lv_obj_get_child(child,1);
                    if(lv_obj_check_type(old,&lv_image_class)&&(!next||lv_obj_check_type(next,&lv_image_class)))return child;
                }
            }
            return nullptr;
        };
        ui_set_page_position(0,6);
        for(int i=0;i<10;++i)frame(40);
        struct Step{int view,pos,direction;};
        const Step steps[]={{0,1,1},{0,2,1},{2,5,1},{4,0,1},{2,5,-1},{0,1,-1},{4,0,-1}};
        for(const auto &step:steps){
            ui_set_page_position(step.pos,6);
            deck_model_request_view(step.view);
            frame(40);frame(80);
            auto* slide=overlay();
            if(!slide||lv_obj_get_child_count(slide)!=2){fprintf(stderr,"missing full slide to view=%d page=%d\n",step.view,step.pos);return 31;}
            auto* old=lv_obj_get_child(slide,0);auto* next=lv_obj_get_child(slide,1);
            int oy=lv_obj_get_y(old),ny=lv_obj_get_y(next);
            if((ny-oy)!=step.direction*height||oy*step.direction>=0||ny*step.direction<=0){
                fprintf(stderr,"incorrect slide: view=%d page=%d old=%d new=%d\n",step.view,step.pos,oy,ny);return 32;
            }
            printf("slide view=%d page=%d old=%d new=%d\n",step.view,step.pos,oy,ny);
            for(int i=0;i<8;++i)frame(40);
            if(overlay()){fprintf(stderr,"slide overlay did not release\n");return 33;}
        }
        // A physical swipe, then deliberately split the layout and page-position
        // messages across render ticks, as happens on a busy serial connection.
        ui_set_page_position(1,6);deck_model_request_view(0);
        for(int i=0;i<9;++i)frame(40);
        char line[256];while(deck_model_take_line(line,sizeof(line))){}
        touching=true;
        for(int i=0;i<=8;++i){touch_at={360,340-i*25};frame(20);}
        touching=false;frame(20);frame(40);
        bool nav=false;while(deck_model_take_line(line,sizeof(line)))if(strstr(line,"\"do\":\"next\""))nav=true;
        if(!nav){fprintf(stderr,"synthetic swipe failed to dispatch navigation\n");return 34;}
        if(!show(R"({"buttons":[{"id":1,"label":"Different tile","icon":"lc:e13d"}]})","main","system",false))return 35;
        frame(40);
        auto* held=overlay();
        if(!held||lv_obj_get_child_count(held)!=1){fprintf(stderr,"old page not held before position\n");return 36;}
        ui_set_page_position(2,6);frame(40);frame(80);
        auto* slide=overlay();
        if(!slide||lv_obj_get_child_count(slide)!=2){fprintf(stderr,"held frame never became slide\n");return 37;}
        for(int i=0;i<8;++i)frame(40);
        if(overlay())return 38;
        puts("7 full-content animations and delayed-packet hold verified");
        return 0;
    }

    if (getenv("BATDECK_BOOT_CAPTURE")) {
        const char* theme=getenv("BATDECK_BOOT_THEME");
        if(theme)ui_restore_key_theme(atoi(theme));
        ui_set_firmware_version("1.2.5");
        auto* previous=lv_screen_active();
        ui_boot_start();
        // Force the real LVGL flush, then check the timer's early and completed handoffs.
        lv_timer_handler();lv_refr_now(nullptr);
        auto* splash=lv_screen_active();
        if(splash==previous) {fprintf(stderr,"boot not visible\n");return 3;}
        save_frame(argv[1]);
        for(int i=0;i<6;++i){tick+=100;lv_tick_inc(100);lv_timer_handler();}
        if(lv_screen_active()!=splash) {fprintf(stderr,"early handoff\n");return 4;}
        tick+=75;lv_tick_inc(75);lv_timer_handler();lv_refr_now(nullptr);
        // Boot must be gone, regardless of which ready/offline screen wins.
        if(lv_screen_active()==splash||lv_screen_active()==nullptr) return 5;
        save_frame(std::string(argv[1])+".after.ppm");
        printf("Boot captured and handed off after 675ms\n");return 0;
    }
    std::ifstream manifest(argv[1]);
    std::string line;
    int failures = 0;
    while (std::getline(manifest, line)) {
        std::vector<std::string> field;
        std::stringstream split(line);
        for (std::string part; std::getline(split, part, '\t');) field.push_back(part);
        if (field.size() == 4 && field[0] == "image") {
            if (!upload(field[1], field[2], read_file(field[3]))) { fprintf(stderr, "image refused: %s\n", field[1].c_str()); ++failures; }
        } else if ((field.size() == 4 || field.size() == 8) && field[0] == "preview") {
            if (!preview(field)) ++failures;
        } else if (field.size() == 6 && field[0] == "screen") {
            if (!show(read_file(field[2]), field[3], field[4], field[5] == "1")) { fprintf(stderr, "layout refused: %s\n", field[2].c_str()); ++failures; continue; }
            deck_model_note_host();
            updates();
            save_frame(field[1]);
        } else if (field.size() == 3 && field[0] == "agents") {  // "agents out-file json-file": the agents screen
            if (!deck_model_agents_from_json(read_file(field[2]).c_str())) { fprintf(stderr, "agents refused: %s\n", field[2].c_str()); ++failures; continue; }
            ui_show_view(1);
            deck_model_note_host();
            updates();
            save_frame(field[1]);
        }
    }
    return failures ? 1 : 0;
}
