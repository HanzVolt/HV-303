#!/usr/bin/env python3
"""Build docs/MANUAL.md -> release/TB303-3030-v<version>-Manual.pdf (Markdown -> HTML -> headless Chrome).
v1.6: the PDF name follows TB303_VER (was always the v1.4 name, renamed by release.sh)."""
import markdown, subprocess, pathlib, re, os
VER = os.environ.get("TB303_VER", "1.8-3030")   # (the footer, the title and the PDF name)
ROOT = pathlib.Path(__file__).resolve().parent.parent   # v2.0 copy: the repo it sits in (was /workspace/tb303-firmware)
md = (ROOT / "docs/MANUAL.md").read_text()
body = markdown.markdown(md, extensions=["tables", "attr_list", "md_in_html", "toc", "sane_lists"])
# section headings 2..14 start on a new page (12 = Screen mirror, kept with the previous page)
body = re.sub(r'<h2 id="((?!12-)\d+-)', r'<h2 class="newpage" id="\1', body)
css = r"""
@page { size: A4; margin: 16mm 15mm 17mm 15mm; background: #141313;
  @bottom-right { content: "HV-303 / TB-303 firmware v{VER}  ·  " counter(page); color: #8a7f74;
                  font: 8pt 'Barlow Condensed', sans-serif; letter-spacing: .06em; }
  @bottom-left { content: ""; border-top: 1.2pt solid #e8671c; width: 30mm; vertical-align: top; margin-top: 6mm; } }
@page :first { margin: 0; @bottom-right { content: none } @bottom-left { content: none; border: 0 } }
html { -webkit-print-color-adjust: exact; print-color-adjust: exact; }
body { font-family: 'Inter', 'Noto Sans', sans-serif; font-size: 9.6pt; line-height: 1.45; color: #e9e4dc; margin: 0; }
h1, h2, h3, h4 { font-family: 'Barlow Condensed', sans-serif; letter-spacing: .02em; }
h2 { font-size: 23pt; color: #f2efe9; margin: 0 0 10pt; padding: 0 0 5pt; border-bottom: 2pt solid #e8671c; text-transform: uppercase; }
h2.newpage { break-before: page; }
h3 { font-size: 14pt; color: #ff8a3d; margin: 16pt 0 6pt; break-after: avoid; }
h4 { font-size: 12pt; color: #c6f24e; margin: 14pt 0 4pt; break-after: avoid; text-transform: uppercase; }
p { margin: 5pt 0; }
a { color: #ff8a3d; text-decoration: none; }
strong, b { color: #fff; }
code { font-family: 'DejaVu Sans Mono', monospace; font-size: 8.4pt; color: #c6f24e; background: #23211f; padding: 0 2pt; border-radius: 2pt; }
ul, ol { margin: 4pt 0 6pt; padding-left: 16pt; } li { margin: 2pt 0; }
hr { display: none; }
table { border-collapse: collapse; width: 100%; margin: 6pt 0 10pt; font-size: 8.8pt; break-inside: auto; }
tr { break-inside: avoid; }
th { white-space: nowrap; background: #e8671c; color: #141313; font-family: 'Barlow Condensed', sans-serif; font-size: 10pt; text-align: left;
     padding: 3.5pt 6pt; letter-spacing: .03em; text-transform: uppercase; }
td { padding: 3.5pt 6pt; border-bottom: 0.6pt solid #3a3531; vertical-align: top; }
tr:nth-child(even) td { background: #1d1b1a; }
td strong { color: #ffb27a; }
blockquote { margin: 8pt 0; padding: 6pt 10pt; background: #1f1d1b; border-left: 3pt solid #c6f24e; border-radius: 0 4pt 4pt 0; break-inside: avoid; }
blockquote p { margin: 3pt 0; }
figure { margin: 8pt 0 10pt; text-align: center; break-inside: avoid; }
figure img { width: 100%; border: 1pt solid #3a3531; border-radius: 4pt; image-rendering: pixelated; }
figure.small img { width: 40%; }
figcaption { font-size: 8.2pt; color: #a89c90; margin-top: 3pt; font-style: italic; }
.figrow { display: flex; gap: 10pt; break-inside: avoid; } .figrow figure { flex: 1; }
/* cover */
.cover { height: 297mm; box-sizing: border-box; padding: 70mm 22mm 0; position: relative;
  background: radial-gradient(circle at 80% 18%, rgba(232,103,28,.35), transparent 45%),
              radial-gradient(circle at 10% 90%, rgba(198,242,78,.16), transparent 40%), #141313; }
.cover::before { content: ""; position: absolute; left: 22mm; top: 58mm; width: 40mm; height: 3pt; background: #e8671c; }
.cover h1 { font-size: 46pt; line-height: 1.02; margin: 0 0 12pt; color: #fff; text-transform: uppercase; }
.cover-sub { font-size: 15pt; color: #ffb27a; font-family: 'Barlow Condensed', sans-serif; }
.cover-ver { font-size: 20pt; color: #c6f24e; font-family: 'Barlow Condensed', sans-serif; margin-top: 30pt; }
.cover-dev { font-size: 11pt; color: #e9e4dc; margin-top: 8pt; }
.cover-by { position: absolute; bottom: 24mm; left: 22mm; color: #8a7f74; font-size: 10pt; letter-spacing: .1em; text-transform: uppercase; }
/* contents */
#contents + ol { font-size: 12pt; line-height: 1.9; font-family: 'Barlow Condensed', sans-serif; columns: 1; }
#contents + ol a { color: #e9e4dc; }
#contents + ol li::marker { color: #e8671c; }
/* cheat sheet: one page */
.cheat h2 { font-size: 20pt; margin-bottom: 6pt; }
.cheat-grid { display: grid; grid-template-columns: 0.82fr 1.18fr; gap: 12pt; font-size: 8.6pt; line-height: 1.38; }
.cheat table { font-size: 8.4pt; margin: 2pt 0 8pt; }
.cheat th { font-size: 8.8pt; padding: 2.6pt 5pt; }
.cheat td { padding: 2.6pt 5pt; }
.cheat p { margin: 5pt 0; }
"""
css = css.replace("{VER}", VER)
html = f"""<!doctype html><html><head><meta charset="utf-8"><base href="{(ROOT / "docs").as_uri()}/"><title>HV-303 / TB-303 firmware v{VER} manual</title>
<style>{css}</style></head><body>{body}</body></html>"""
out_html = pathlib.Path("/tmp/hv303-v2-MANUAL.html")   # v2.0 copy: scratch HTML, not the shared manual-build folder
out_html.write_text(html)
pdf = ROOT / f"release/TB303-3030-v{VER.split('-')[0]}-Manual.pdf"
subprocess.run(["google-chrome", "--headless=new", "--no-sandbox", "--disable-gpu", "--no-pdf-header-footer",
                "--allow-file-access-from-files", f"--print-to-pdf={pdf}", out_html.as_uri()], check=True,
               stderr=subprocess.DEVNULL)
print(pdf)
