"""Check the enrollment device type the browser sends against the evidence-service contract.

The field must stay editable (the issuer's allow-list is M5 / 其他 ESP32 / 小智, and a
new board may need a different value), default to an accepted value, and be carried
both to the evidence upload and into the signed request.
"""
from pathlib import Path
from html.parser import HTMLParser
import re, sys

root = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(root / 'tools'))
from usb_admin import render_management_page


class DeviceKind(HTMLParser):
    def __init__(self):
        super().__init__()
        self.value = None
        self.hint = ''
        self._in_hint = False

    def handle_starttag(self, tag, attrs):
        a = dict(attrs)
        if tag == 'input' and a.get('id') == 'deviceKind':
            self.value = a.get('value')
        if a.get('id') == 'deviceKindHelp':
            self._in_hint = True

    def handle_endtag(self, tag):
        if tag == 'p':
            self._in_hint = False

    def handle_data(self, data):
        if self._in_hint:
            self.hint += data


src = (root / 'ui-preview-firmware/main/web.html').read_text()
cmake = (root / 'ui-preview-firmware/main/CMakeLists.txt').read_text()
device_web = (root / 'ui-preview-firmware/main/device_web.c').read_text()

for s3, expected in [(True, '其他 ESP32'), (False, 'M5')]:
    page = render_management_page(src, s3).decode()
    p = DeviceKind()
    p.feed(page)
    assert p.value == expected, (p.value, expected)
    for accepted in ('M5', '其他 ESP32', 'AI Passport'):   # hint must list what the issuer documents
        assert accepted in p.hint, p.hint
    assert '@FMO_WEB_ENROLL_KIND@' not in page
    branch = cmake.split('elseif(IDF_TARGET STREQUAL "esp32")')[0 if s3 else 1]
    assert re.search(r'set\(FMO_WEB_ENROLL_KIND "' + re.escape(expected) + r'"\)', branch), branch[:200]

# Editable: not disabled/readonly, and not back to a single-option select
assert not re.search(r'id="deviceKind"[^>]*\bdisabled\b', src)
assert not re.search(r'id="deviceKind"[^>]*\breadonly\b', src)
assert '<select id="deviceKind"' not in src

# The chosen value must reach both the evidence upload and the signed request
assert "deviceKind:$('deviceKind').value" in src
assert "device:$('deviceKind').value.trim()" in src
assert 'cJSON_AddStringToObject(out,"device",device_kind[0]?device_kind:FMO_ENROLL_DEVICE)' in device_web
assert 'js(j,"device")' in device_web
assert "upload.status===429" in src

print('PASS enrollment device type: editable, accepted default per board, carried to evidence and signed request')
