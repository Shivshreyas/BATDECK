import pathlib,unittest
root=pathlib.Path(__file__).resolve().parents[1]
class FullSlideContract(unittest.TestCase):
    def test_transition_uses_generic_opaque_snapshots(self):
        src=(root/'main/ui/ui.cpp').read_text(encoding='utf-8')
        self.assertIn('lv_snapshot_take(views[index],LV_COLOR_FORMAT_RGB565)',src)
        self.assertIn('page_slide_overlay=box(views[index]',src)
        self.assertIn('lv_anim_set_completed_cb',src)
    def test_capture_outgoing_and_start_after_view_change(self):
        src=(root/'main/ui/ui.cpp').read_text(encoding='utf-8')
        self.assertIn('remember_page_for_slide(view)',src)
        self.assertIn('view!=animated_view',src)
        self.assertIn('start_page_slide(view,direction)',src)
        self.assertIn('cancel_page_slide()',src)
    def test_snapshot_enabled_in_defaults(self):
        self.assertIn('CONFIG_LV_USE_SNAPSHOT=y',(root/'sdkconfig.defaults').read_text())
if __name__=='__main__':unittest.main()
