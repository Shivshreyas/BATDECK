import json
from unittest.mock import Mock
from host_support import HostCase
from panel_serial import PanelSerial
class SyncTests(HostCase):
    def daemon_at(self,view='dashboard',context_page='main'):
        d=self.daemon()
        d.device_info={'dashboard':True,'boardId':'batdeck-p4-waveshare43','protocol':4}
        d.panel.info=d.device_info
        d.panel.assets_sent={}
        d.panel.probe_view=Mock(return_value={'view':view,'profile':d.profile,'page':context_page,'canBack':False})
        d.panel_view=None
        return d
    def test_dashboard_reconnect_next_is_first_shortcuts(self):
        d=self.daemon_at()
        expected=d.panel_page_sequence()[1][1]
        d.recover_panel_view()
        d.cycle_panel_page(1)
        self.assertEqual(d.page,expected)
        self.assertEqual(d.panel_view,0)
    def test_two_swipes_are_not_discarded(self):
        d=self.daemon_at()
        sequence=d.panel_page_sequence()
        d.recover_panel_view()
        d.cycle_panel_page(1)
        first=(d.panel_view,d.page)
        d.cycle_panel_page(1)
        self.assertEqual(first,(0,sequence[1][1]))
        self.assertEqual(d.page,sequence[2][1])
    def test_preserve_existing_valid_shortcuts_page(self):
        d=self.daemon_at('keys')
        actual=d.panel_page_sequence()[2][1]
        d.panel.probe_view.return_value['page']=actual
        d.recover_panel_view()
        self.assertEqual(d.page,actual)
        self.assertEqual(d.panel_view,0)
    def test_optional_legacy_diagnostic_failure(self):
        d=self.daemon_at()
        d.panel.probe_view.return_value=None
        d.recover_panel_view()
        self.assertIsNone(d.panel_view)
    def test_diagnostic_parser(self):
        p=PanelSerial.__new__(PanelSerial)
        p.info={'boardId':'batdeck-p4-waveshare43'}
        p.send_line=Mock()
        p.read_lines=Mock(return_value=['FQ_UI_STATUS '+json.dumps({'screen':0,'labels':json.dumps({'view':'dashboard','page':'main','profile':'main'})})])
        self.assertEqual(p.probe_view()['view'],'dashboard')
        p.send_line.assert_called_once_with('FQ_UI_STATUS')

    def test_post_snapshot_event_is_retained_in_order(self):
        p=PanelSerial.__new__(PanelSerial)
        p.info={'boardId':'batdeck-p4-waveshare43'}
        p.send_line=Mock()
        p.rx=bytearray(b'partial')
        p.read_lines=Mock(return_value=['FQ_UI_STATUS '+json.dumps({'screen':0,'labels':json.dumps({'view':'dashboard'})}), '{"type":"nav","do":"next"}'])
        self.assertEqual(p.probe_view()['view'],'dashboard')
        self.assertEqual(p.rx,b'{"type":"nav","do":"next"}\npartial')

    def test_busy_and_unsupported_diagnostics_leave_state_untouched(self):
        p=PanelSerial.__new__(PanelSerial)
        p.info={'boardId':'batdeck-p4-waveshare43'}
        p.send_line=Mock()
        p.read_lines=Mock(return_value=['FQ_UI_STATUS {"screen":-1,"labels":"UI busy"}'])
        self.assertIsNone(p.probe_view())
        p.info={'boardId':'legacy'}
        p.send_line.reset_mock()
        self.assertIsNone(p.probe_view())
        p.send_line.assert_not_called()

    def test_reconnect_replaces_stale_view_and_keeps_valid_context(self):
        d=self.daemon_at('mixer')
        d.panel_view=0
        actual=d.panel_page_sequence()[2][1]
        d.panel.probe_view.return_value['page']=actual
        d.recover_panel_view()
        self.assertEqual(d.panel_view,2)
        self.assertEqual(d.page,actual)
