import pathlib, unittest
root=pathlib.Path(__file__).resolve().parents[1]
class DirtyRenderContract(unittest.TestCase):
    def test_p4_uses_dirty_region_double_buffering(self):
        src=(root/'main/main.cpp').read_text(encoding='utf-8')
        self.assertIn('cfg.tear_avoid_mode = ESP_LV_ADAPTER_TEAR_AVOID_MODE_DOUBLE_DIRECT;',src)
    def test_direct_rotation_has_capture_and_cpu_region_offset(self):
        src=(root/'components/espressif__esp_lvgl_adapter/src/display/bridge/v9/lvgl_bridge_v9.c').read_text(encoding='utf-8')
        direct=src.split('static void display_bridge_v9_flush_direct_rotate(')[-1].split('static void display_bridge_v9_flush_full_rotate(')[0]
        self.assertIn('batdeck_capture_frame(color_map',direct)
        self.assertIn('region_src',src)
if __name__=='__main__':unittest.main()
