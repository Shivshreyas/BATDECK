import pathlib,sys,threading,unittest
from unittest.mock import patch
sys.path.insert(0,str(pathlib.Path(__file__).resolve().parents[1]/'host'))
from panel_serial import PanelSerial

class FakeLayoutPanel(PanelSerial):
    def __init__(self,fast=True,bad=False):
        self.info={'boardId':'batdeck-p4-waveshare43','cfgAck':int(fast)}
        self.write_lock=threading.RLock()
        self.cfg_done=threading.Event();self.cfg_reply=''
        self.cfg_block_done=threading.Event();self.cfg_block_reply=''
        self.lines=[];self.accepted='';self.buffer='';self.bad=bad
        self.log=lambda *a: None
    def send_line(self,line):
        self.lines.append(line)
        if line.strip()=='AD_CFG_BEGIN': self.buffer=''
        elif line.startswith('AD_CFG_BLOCK '):
            _,offset,data=line.split(' ',2)
            if int(offset)==len(self.buffer): self.buffer+=data
            self.cfg_block_reply='AD_CFG_BLOCK OK '+str(len(self.buffer)+(1 if self.bad else 0))
            self.cfg_block_done.set()
        elif line.startswith('AD_CFG_DATA '): self.buffer+=line[12:]
        elif line=='AD_CFG_END':
            self.accepted=self.buffer
            self.cfg_reply='AD_CFG_END OK 12';self.cfg_done.set()

class LayoutTransportTests(unittest.TestCase):
    def test_fast_supported_no_fixed_pauses_and_exact_payload(self):
        p=FakeLayoutPanel();payload='a'*2260
        with patch('panel_serial.time.sleep') as sleep:p.push_payload(payload)
        self.assertEqual(p.accepted,payload)
        self.assertEqual(sum(x.startswith('AD_CFG_BLOCK ') for x in p.lines),3)
        sleep.assert_not_called()
    def test_legacy_unchanged(self):
        p=FakeLayoutPanel(fast=False);payload='a'*2260
        with patch('panel_serial.time.sleep') as sleep:p.push_payload(payload)
        self.assertEqual(p.accepted,payload);self.assertEqual(sleep.call_count,6)
        self.assertFalse(any(x.startswith('AD_CFG_BLOCK ') for x in p.lines))
    def test_bad_block_ack_restarts_legacy_and_disables_fast(self):
        p=FakeLayoutPanel(bad=True);payload='a'*2260
        with patch('panel_serial.time.sleep') as sleep:p.push_payload(payload)
        self.assertEqual(p.accepted,payload);self.assertEqual(sleep.call_count,6)
        self.assertEqual(sum(x.strip()=='AD_CFG_BEGIN' for x in p.lines),2)
        p.lines.clear()
        with patch('panel_serial.time.sleep'):p.push_payload(payload)
        self.assertFalse(any(x.startswith('AD_CFG_BLOCK ') for x in p.lines))
if __name__=='__main__':unittest.main()
