from pathlib import Path
import unittest, tempfile, struct, hashlib, json
from unittest.mock import Mock, patch
from test_firmware_update import fw, fake_build, rewrite
BOARD='batdeck-p4-waveshare43'
HEALTHY={'boardId':BOARD,'protocol':4,'ota':1,'w':800,'h':480,'firmwareVersion':'1.2.5'}
def entry(t,s,o,n,label):
    return struct.pack('<HBBII16sI',0x50aa,t,s,o,n,label.encode().ljust(16,b'\0'),0)
def table():
    raw=b''.join(entry(*x) for x in [(1,2,0x11000,0x4000,'nvs'),(1,0,0x15000,0x2000,'otadata'),(1,1,0x17000,0x1000,'phy_init'),(0,0x10,0x20000,0x600000,'ota_0'),(0,0x11,0x620000,0x600000,'ota_1'),(1,0x82,0xc20000,0x3f0000,'storage')])
    return (raw+b'\xeb\xeb'+b'\xff'*14+hashlib.md5(raw).digest()).ljust(3072,b'\xff')
def app():
    raw=bytearray(100)
    raw[0]=0xe9
    raw[12:14]=(18).to_bytes(2,'little')
    return bytes(raw)
class GuardTests(unittest.TestCase):
    def setUp(self):
        self.t=tempfile.TemporaryDirectory();self.addCleanup(self.t.cleanup);self.root=Path(self.t.name)
        build=fake_build(self.root, slots=True)
        (build/'partition_table/partition-table.bin').write_bytes(table())
        (build/'tessera.bin').write_bytes(app())
        cfg=json.loads((build/'flasher_args.json').read_text())
        cfg['flash_settings']['flash_size']='32MB';cfg['flash_files']={'0x2000':'bootloader/bootloader.bin','0x10000':'partition_table/partition-table.bin','0x15000':'ota_data_initial.bin','0x20000':'tessera.bin'}
        (build/'flasher_args.json').write_text(json.dumps(cfg))
        self.path=fw.build_package(build,self.root/'dist','1.2.6',4,board=BOARD)
    def package(self):return fw.load_package(self.path,(4,))
    def test_select_real_app_not_partition_table(self):
        p=self.package()
        self.assertEqual(p.app.offset,0x20000)
        self.assertEqual(p.app.data,app())
    def test_valid_update_uses_only_application_bytes(self):
        p=self.package();ota=Mock();esptool=Mock()
        fw.install(p,'COM3',lambda port:HEALTHY,ota=ota,runner=esptool)
        self.assertEqual(ota.call_args.args[:2],('COM3',app()))
        esptool.assert_not_called()
    def test_raw_path_always_refused_even_force(self):
        p=self.package();ota=Mock();esptool=Mock()
        for mode in ['app','full']:
            with self.assertRaises(fw.InstallError):fw.command_line(p,'COM3',self.root,mode)
        with self.assertRaises(fw.InstallError):fw.install(p,'COM3',lambda port:HEALTHY,mode='full',force=True,ota=ota,runner=esptool)
        ota.assert_not_called();esptool.assert_not_called()
    def test_no_ota_without_exact_handshake_even_force(self):
        p=self.package();ota=Mock();esptool=Mock()
        for info in [None, {},HEALTHY|{'boardId':'tessera-p4'},HEALTHY|{'ota':0},HEALTHY|{'protocol':3},HEALTHY|{'w':1024}]:
            with self.subTest(info=info),self.assertRaises(fw.InstallError):fw.install(p,'COM3',lambda port:info,force=True,ota=ota,runner=esptool)
        ota.assert_not_called();esptool.assert_not_called()
    def test_tampered_table_with_matching_manifest_hash_rejected(self):
        import zipfile
        with zipfile.ZipFile(self.path) as z: m=json.loads(z.read('manifest.json'))
        bad=bytearray(table());bad[3*32+4:3*32+8]=(0x10000).to_bytes(4,'little')
        next(f for f in m['files'] if f['file']=='partition-table.bin')['sha256']=fw.sha256(bad)
        rewrite(self.path,files_data={'partition-table.bin':bytes(bad)},files=m['files'])
        with self.assertRaises(fw.PackageError):self.package()

    def test_reopened_wrong_device_never_receives_ota(self):
        panel=Mock(info=HEALTHY|{'boardId':'tessera-p4'})
        with patch('panel_serial.PanelSerial',return_value=panel):
            with self.assertRaises(fw.InstallError):fw.serial_ota('COM3',app(),Mock(),expected_board=BOARD)
        panel.ota_upload.assert_not_called()
        panel.close.assert_called_once()

    def test_reopened_matching_device_gets_only_app(self):
        panel=Mock(info=HEALTHY)
        with patch('panel_serial.PanelSerial',return_value=panel):
            fw.serial_ota('COM3',app(),Mock(),expected_board=BOARD)
        self.assertEqual(panel.ota_upload.call_args.args[0],app())
        panel.close.assert_called_once()

    def test_wrong_package_protocol_refused(self):
        rewrite(self.path,protocol=3)
        with self.assertRaises(fw.PackageError):fw.load_package(self.path,(3,4))

    def test_editor_rejects_raw_mode_before_starting_worker(self):
        from tessera_app import Editor
        fake=Mock()
        with self.assertRaises(fw.InstallError):
            Editor.install_firmware(fake,{'package':str(self.path),'mode':'full','force':True})
        fake.firmware_lock.acquire.assert_not_called()
