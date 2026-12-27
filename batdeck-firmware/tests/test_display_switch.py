"""Exercise the two-buffer handoff with a completion at the first legal instant."""
from pathlib import Path
import re
import unittest


BRIDGE = (Path(__file__).resolve().parents[1] /
          'components/espressif__esp_lvgl_adapter/src/display/bridge/v9/lvgl_bridge_v9.c')


def body(name):
    source = BRIDGE.read_text(encoding='utf-8')
    start = re.search(r'\bdisplay_bridge_v9_' + name + r'\([^;{}]*\)\s*\{', source).end()
    return source[start:source.index('\n}', start)]


class DisplaySwitchTests(unittest.TestCase):
    def test_completion_before_submit_returns_releases_the_old_front_buffer(self):
        # The rotated panel has no spare buffer. Its only interrupt can arrive
        # immediately after the driver records the submit, before the caller runs.
        flush = body('flush_full_rotate')
        if 'submit_double_buffer(' in flush:
            submit = body('submit_double_buffer')
            self.assertLess(submit.index('prepare_double_wait('), submit.index('blit_full_frame('))
            self.assertLess(submit.index('blit_full_frame('), submit.index('arm_double_wait_after_submit('))
            self.assertIn('complete_double_wait_isr(', body('handle_frame_buf_complete'))
            self.assertIn('switch_seq == submitted_switch_seq', body('arm_double_wait_after_submit'))
            return

        busy = []
        free = []
        for call in re.findall(r'(blit_full_frame|mark_buf_busy|wait_free_buf)\(', flush):
            if call == 'blit_full_frame' and busy:
                free.append(busy.pop())
            elif call == 'mark_buf_busy':
                busy.append('old front')
            elif call == 'wait_free_buf':
                self.assertEqual(free, ['old front'], 'early completion lost, LVGL waits forever')


if __name__ == '__main__':
    unittest.main()
