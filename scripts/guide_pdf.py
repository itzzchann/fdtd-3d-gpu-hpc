#!/usr/bin/env python3
"""HUONG_DAN_CAI_DAT.md -> HUONG_DAN_CAI_DAT.pdf (cần python3-markdown và Docker image local/lo-render)."""
import os, shutil, subprocess
from pathlib import Path
import markdown

ROOT = Path(__file__).resolve().parent.parent
src, out = ROOT / 'HUONG_DAN_CAI_DAT.md', ROOT / 'HUONG_DAN_CAI_DAT.pdf'
CSS = """
@page { size: A4; margin: 18mm 17mm 18mm 17mm; }
body { font-family: 'DejaVu Sans', sans-serif; font-size: 10.5pt; line-height: 1.5; color: #1a1a1a; }
h1, h2, h3 { font-family: 'DejaVu Sans', sans-serif; }
h1 { font-size: 19pt; margin: 0 0 4pt; color: #0b3d6e; }
h2 { font-size: 14pt; margin: 18pt 0 6pt; padding-bottom: 3pt; border-bottom: 1.5px solid #0b3d6e; color: #0b3d6e; break-after: avoid; }
h3 { font-size: 11.5pt; margin: 12pt 0 4pt; break-after: avoid; }
table { border-collapse: collapse; width: 100%; margin: 6pt 0 10pt; font-size: 9.5pt; break-inside: avoid; }
th, td { border: 1px solid #b8c4d0; padding: 4pt 6pt; text-align: left; vertical-align: top; }
th { background: #e8eef5; }
code { font-family: 'DejaVu Sans Mono', monospace; font-size: 9.5pt; background: #f1f3f5; padding: 0 2pt; border-radius: 2pt; }
pre { background: #f1f3f5; border-left: 3px solid #0b3d6e; padding: 7pt 9pt; font-size: 9pt; line-height: 1.4; white-space: pre-wrap; break-inside: avoid; }
pre code { background: none; padding: 0; }
a { color: #0b3d6e; text-decoration: none; }
"""
body = markdown.markdown(src.read_text(encoding='utf-8'), extensions=['tables', 'fenced_code'])
# LibreOffice đọc CSS hạn chế: thêm thuộc tính HTML cho bảng để có viền và nền tiêu đề.
body = body.replace('<table>', '<table border="1" cellspacing="0" cellpadding="5" width="100%">').replace('<th>', '<th bgcolor="#e8eef5">')
build = ROOT / 'build' / 'guide'; build.mkdir(parents=True, exist_ok=True)
(build / 'guide.html').write_text(f'<!DOCTYPE html><html lang="vi"><head><meta charset="utf-8"><title>Hướng dẫn cài đặt</title>'
                                  f'<style>{CSS}</style></head><body>{body}</body></html>', encoding='utf-8')
# Chuyển bằng LibreOffice trong Docker (image local/lo-render, xem report/lo/Dockerfile).
subprocess.run(['docker', 'run', '--rm', '-u', f'{os.getuid()}:{os.getgid()}', '-v', f'{build}:/w', '-w', '/w', 'local/lo-render',
                'soffice', '-env:UserInstallation=file:///tmp/lo', '--headless', '--infilter=HTML (StarWriter)',
                '--convert-to', 'pdf:writer_pdf_Export', 'guide.html'], check=True, capture_output=True)
shutil.copy(build / 'guide.pdf', out)
print(out)
