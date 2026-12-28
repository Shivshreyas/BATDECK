from collections import OrderedDict
from unittest.mock import Mock
import time
from host_support import HostCase

class PrefetchTests(HostCase):
    def setup_daemon(self):
        d=self.daemon()
        d.panel.info={'boardId':'batdeck-p4-waveshare43','imgAck':1}
        d.device_info={'dashboard':True}
        d.panel.assets_sent=OrderedDict()
        d.panel.cache_bytes=8*1024*1024
        d.profile='main';d.page='main';d.panel_view=4
        d.config['profiles']['main']['pages']={'main':[{'id':1,'icon':'im:a'}], 'system':[{'id':1,'icon':'im:b'}], 'tools':[{'id':1,'icon':'im:c'}], 'audio':[]}
        d.current_buttons=Mock(return_value=[{'id':1,'label':'A','icon':'im:a'}])
        d.assets=Mock(read=Mock(return_value=b'ADI1'+bytes((72,72,1))))
        def send(buttons,*args,**kwargs):
            name=buttons[0]['icon'];d.panel.assets_sent[name]=72*72*4
            return True
        d.panel.push_assets.side_effect=send
        d.push_page(force=True)
        d.last_activity=time.monotonic()-2
        return d
    def test_dashboard_idle_warms_current_then_next_page_without_layout(self):
        d=self.setup_daemon()
        d.pump_page_icons();d.pump_page_icons()
        self.assertEqual([args.args[0][0]['icon'] for args in d.panel.push_assets.call_args_list],['im:a','im:b'])
        self.assertEqual(d.panel.push_buttons.call_count,1)
    def test_warmed_adjacent_page_no_resend(self):
        d=self.setup_daemon()
        d.pump_page_icons();d.pump_page_icons()
        d.panel_view=0;d.page='system';d.current_buttons.return_value=[{'id':1,'label':'B','icon':'im:b'}]
        d.push_page(force=True)
        self.assertNotIn('im:b',d.page_asset_pending)
    def test_prefetch_budget_protects_existing_cache(self):
        d=self.setup_daemon()
        d.pump_page_icons()
        d.panel.assets_sent['im:other']=2*1024*1024
        d.pump_page_icons()
        self.assertEqual(d.panel.push_assets.call_count,1)
    def test_preempted_prefetch_retries_without_layout(self):
        d=self.setup_daemon()
        d.pump_page_icons()
        def interrupt(*args,**kwargs):
            d.submit(('cycle-page',1))
            self.assertTrue(kwargs['should_yield']())
            return False
        d.panel.push_assets.side_effect=interrupt
        d.pump_page_icons()
        self.assertNotIn('im:b',d.panel.assets_sent)
        self.assertEqual(d.panel.push_buttons.call_count,1)
    def test_dashboard_recent_touch_does_not_start_background_transfer(self):
        d=self.setup_daemon();d.last_activity=time.monotonic()
        d.pump_page_icons()
        d.panel.push_assets.assert_not_called()
    def test_mixer_never_prefetches(self):
        d=self.setup_daemon();d.panel_view=2
        d.pump_page_icons()
        d.panel.push_assets.assert_not_called()
