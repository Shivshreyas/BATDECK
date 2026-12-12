"""Dashboard capability, navigation and live metadata boundaries."""
import json
import sys
from pathlib import Path
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'host'))
import cockpit
import tesserad as deck
from host_support import HostCase


class DashboardTests(HostCase):
    def dashboard(self):
        daemon = self.daemon()
        daemon.device_info = {'protocol': 4, 'dashboard': True}
        return daemon

    def test_home_opens_dashboard_and_clears_folder_history(self):
        daemon = self.dashboard()
        daemon.switch_page('system', folder=True)
        daemon.run_action({'type': 'home'})
        self.assertEqual((daemon.page, daemon.folder_stack, daemon.panel_view), ('main', [], 4))
        daemon.panel.send_line.assert_any_call('AD_VIEW dashboard')

    def test_shortcuts_opens_the_existing_main_page(self):
        daemon = self.dashboard()
        daemon.panel_view = 4
        daemon.handle_job(('dashboard-shortcuts',))
        self.assertEqual((daemon.page, daemon.panel_view), ('main', 0))
        daemon.panel.send_line.assert_any_call('AD_VIEW keys')

    def test_status_is_a_native_view_without_a_folder_layer(self):
        daemon = self.dashboard()
        before = (daemon.page, list(daemon.folder_stack))
        daemon.run_action({'type': 'folder', 'page': 'status'})
        self.assertEqual((daemon.page, daemon.folder_stack), before)
        self.assertEqual(daemon.panel_view, 3)
        daemon.panel.send_line.assert_any_call('AD_VIEW status')

    def test_cycle_wraps_mixer_to_dashboard_then_shortcuts(self):
        daemon = self.dashboard()
        pages = daemon.config['profiles'][daemon.profile]['pages']
        pages['audio'] = pages.pop('audio')
        daemon.panel_view = 2
        daemon.cycle_panel_page(1)
        self.assertEqual(daemon.panel_view, 4)
        daemon.panel.send_line.assert_any_call('AD_VIEW dashboard')
        daemon.cycle_panel_page(1)
        self.assertEqual((daemon.page, daemon.panel_view), ('main', 0))

    def test_audio_follows_its_reordered_tab(self):
        daemon = self.dashboard()
        pages = daemon.config['profiles'][daemon.profile]['pages']
        daemon.config['profiles'][daemon.profile]['pages'] = {name: pages[name] for name in ('main', 'audio', 'system')}
        daemon.panel_view = 0
        daemon.cycle_panel_page(1)
        self.assertEqual(daemon.panel_view, 2)
        daemon.panel.send_line.assert_any_call('AD_PAGE_POS 2 4')
        daemon.cycle_panel_page(-1)
        self.assertEqual((daemon.page, daemon.panel_view), ('main', 0))

    def test_dashboard_is_not_replaced_by_foreground_app_switches(self):
        daemon = self.dashboard()
        daemon.panel_view = 4
        daemon.args.no_focus = False
        with patch.object(deck, 'foreground_context') as foreground:
            daemon.focus_tick()
        foreground.assert_not_called()

    def test_live_media_payload_is_bounded_even_for_unicode(self):
        payload = cockpit.dashboard_payload({'title': '🎵' * 1000, 'artist': '🎸' * 1000,
                                             'volume': 123, 'status': 'PLAYING', 'speaker_muted': True})
        data = json.loads(payload)
        self.assertEqual((len(data['title']), len(data['artist']), data['volume']), (64, 48, 100))
        self.assertTrue(data['playing'] and data['muted'])
        self.assertLess(len(payload.encode('utf-8')) + len('AD_DASHBOARD '), cockpit.MAX_LINE)

    def test_missing_media_and_audio_remain_unavailable(self):
        data = json.loads(cockpit.dashboard_payload({}))
        self.assertEqual((data['title'], data['artist'], data['volume'], data['playing']), ('', '', -1, False))
