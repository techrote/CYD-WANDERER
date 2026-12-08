#!/usr/bin/env python3
"""Render this project's deliberately simple Markdown guide without dependencies."""
from pathlib import Path
import html
import re

ROOT = Path(__file__).resolve().parents[1]
def inline(value):
    return re.sub(r'\*\*(.*?)\*\*', r'<strong>\1</strong>', html.escape(value))

def render(text):
    output = []
    paragraph = []
    table = []
    def flush():
        if paragraph:
            output.append('<p>' + inline(' '.join(paragraph)) + '</p>')
            paragraph.clear()
        if table:
            rows = [r.strip().strip('|').split('|') for r in table]
            head, body = rows[0], rows[2:]
            output.append('<div class="table"><table><thead><tr>' + ''.join('<th>'+inline(c.strip())+'</th>' for c in head) + '</tr></thead><tbody>')
            output.extend('<tr>'+''.join('<td>'+inline(c.strip())+'</td>' for c in row)+'</tr>' for row in body)
            output.append('</tbody></table></div>')
            table.clear()
    for line in text.splitlines():
        if line.startswith('#'):
            flush()
            level = len(line) - len(line.lstrip('#'))
            output.append(f'<h{level}>'+inline(line[level:].strip())+f'</h{level}>')
        elif line.startswith('|'):
            if paragraph: flush()
            table.append(line)
        elif not line.strip():
            flush()
        else:
            if table: flush()
            paragraph.append(line.strip())
    flush()
    return '\n'.join(output)

if __name__ == '__main__':
    content = render((ROOT/'web/START-HERE.md').read_text())
    page = '''<!doctype html><html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>CYD Expedition Lab — start here</title><style>body{max-width:980px;margin:32px auto;padding:0 22px 60px;background:#0d151e;color:#deebe8;font:16px/1.65 system-ui,Segoe UI,sans-serif}h1{font-size:32px;line-height:1.2}h2{font-size:23px;color:#8ae3b7;margin:40px 0 12px}a{color:#8ae3b7}.table{overflow:auto}table{border-collapse:collapse;width:100%;font-size:14px}td,th{padding:10px 12px;border:1px solid #293e4a;text-align:left;vertical-align:top}th{background:#162934}strong{color:#fff}</style></head><body><p><a href="index.html">← Open Expedition Lab</a> · <a href="START-HERE.md">Markdown guide</a></p>'''+content+'</body></html>\n'
    (ROOT/'web/START-HERE.html').write_text(page)
