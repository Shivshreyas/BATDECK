import sys
import unittest
from pathlib import Path
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'host'))
from platform_windows import processes


class LaunchFallbackTests(unittest.TestCase):
    def launch_error(self, target, code):
        error = OSError('launch failed')
        error.winerror = code
        with patch.object(processes, 'shell_open', side_effect=error), \
             patch.object(processes, 'launch_visible', side_effect=[error, None]) as visible, \
             patch('platform_windows.programs.locate', return_value=None), \
             patch.object(processes.subprocess, 'Popen') as launch:
            if target == 'wt.exe' and code == 1920:
                processes.open_target(target)
                self.assertEqual(visible.call_args.args[0], ['cmd.exe', '/c', 'start', '', 'wt.exe', '-w', 'new'])
            else:
                with self.assertRaises(OSError):
                    processes.open_target(target)
                launch.assert_not_called()

    def test_terminal_alias_fallback(self):
        self.launch_error('wt.exe', 1920)

    def test_other_errors_are_preserved(self):
        self.launch_error('wt.exe', 5)

    def test_arbitrary_targets_never_reach_cmd(self):
        self.launch_error('example.exe & echo unsafe', 1920)

    def test_explorer_uses_visible_process(self):
        with patch.dict(processes.os.environ, {'WINDIR': r'C:\Windows'}), \
             patch.object(processes, 'launch_visible') as launch:
            processes.open_target('shell:MyComputerFolder')
        self.assertEqual(launch.call_args.args[0][-1], 'shell:MyComputerFolder')

    def test_visible_startup_overrides_hidden_host(self):
        with patch.object(processes.subprocess, 'Popen') as launch:
            processes.launch_visible(['example.exe'])
        startup = launch.call_args.kwargs['startupinfo']
        self.assertEqual(startup.wShowWindow, 1)
        self.assertTrue(startup.dwFlags & processes.subprocess.STARTF_USESHOWWINDOW)
