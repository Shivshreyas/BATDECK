from collections import OrderedDict
from unittest.mock import Mock
from host_support import HostCase

class DeferredTests(HostCase):
    def setup_daemon(self):
        d=self.daemon()
        d.panel.info={'boardId':'batdeck-p4-waveshare43','imgAck':1}
        d.panel.assets_sent=OrderedDict()
        d.panel_view=0
        d.current_buttons=Mock(return_value=[{'id':1,'label':'A','icon':'im:a'}])
        d.panel.push_assets.return_value=True
        return d

    def test_layout_before_icons_and_latest_page_only(self):
        d=self.setup_daemon()
        d.push_page(force=True)
        d.panel.push_buttons.assert_called_once()
        d.panel.push_assets.assert_not_called()
        d.current_buttons.return_value=[{'id':1,'label':'B','icon':'im:b'}]
        d.push_page(force=True)
        d.pump_page_icons()
        self.assertEqual(d.panel.push_assets.call_args.args[0],[{'icon':'im:b'}])
        self.assertEqual(d.panel.push_buttons.call_count,2)

    def test_cache_and_retry_without_layout(self):
        d=self.setup_daemon()
        d.panel.assets_sent['im:a']=16
        d.push_page(force=True)
        d.pump_page_icons()
        d.panel.push_assets.assert_not_called()
        d.handle_job(('image-missing','im:a'))
        d.pump_page_icons()
        d.panel.push_assets.assert_called_once()
        self.assertEqual(d.panel.push_buttons.call_count,1)

    def test_cancelled_asset_not_lost(self):
        d=self.setup_daemon()
        d.push_page(force=True)
        d.panel.push_assets.return_value=False
        d.pump_page_icons()
        d.panel.push_assets.return_value=True
        d.pump_page_icons()
        self.assertEqual(d.panel.push_assets.call_count,2)


    def test_interactive_jobs_preempt_but_periodic_push_does_not(self):
        d=self.setup_daemon()
        d.push_page(force=True)
        def send(*args, **kwargs):
            yield_now=kwargs['should_yield']
            d.submit(('push',))
            self.assertFalse(yield_now())
            d.submit(('cycle-page',1))
            self.assertTrue(yield_now())
            return False
        d.panel.push_assets.side_effect=send
        d.pump_page_icons()
        self.assertIn('im:a',d.page_asset_pending)

    def test_stale_request_does_not_requeue_or_drop_cached_icon(self):
        d=self.setup_daemon()
        d.panel.assets_sent['im:old']=16
        d.push_page(force=True)
        d.handle_job(('image-missing','im:old'))
        self.assertIn('im:old',d.panel.assets_sent)
        self.assertNotIn('im:old',d.page_asset_pending)
        self.assertEqual(d.panel.push_buttons.call_count,1)

    def test_duplicate_missing_report_during_upload_does_not_resend(self):
        d=self.setup_daemon()
        d.push_page(force=True)
        d.pump_page_icons()
        d.handle_job(('image-missing','im:a', d.page_asset_sent_at['im:a']-1))
        self.assertNotIn('im:a',d.page_asset_pending)
        self.assertEqual(d.panel.push_buttons.call_count,1)

    def test_not_visible_does_not_transfer(self):
        d=self.setup_daemon()
        d.push_page(force=True)
        d.panel_view=4
        d.pump_page_icons()
        d.panel.push_assets.assert_not_called()
