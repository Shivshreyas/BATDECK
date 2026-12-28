import pathlib,unittest
root=pathlib.Path(__file__).resolve().parents[1]
class FullSlideContract(unittest.TestCase):
    def test_transition_uses_opaque_snapshots_and_finishes_on_view_change(self):
        src=(root/'main/ui/ui.cpp').read_text(encoding='utf-8')
        self.assertTrue('lv_snapshot_take(views[ViewKeys],LV_COLOR_FORMAT_RGB565)' in src,'Missing cached full-view transition')
        self.assertTrue('lv_anim_set_completed_cb' in src,'Missing transition cleanup')
        self.assertTrue('if(changed)cancel_page_slide();' in src,'View changes must cancel cached transition')
    def test_snapshot_enabled_in_defaults(self):
        self.assertTrue('CONFIG_LV_USE_SNAPSHOT=y' in (root/'sdkconfig.defaults').read_text(),'Snapshot renderer missing')
if __name__=='__main__':unittest.main()
