"""Snapshot PicoCart content read-only and build its dated GitHub Pages guide."""
from pathlib import Path
import argparse, hashlib, html, json, shutil, zipfile
from datetime import date as calendar_date

def sha(data):
    return hashlib.sha256(data).hexdigest()

def main():
    parser=argparse.ArgumentParser()
    parser.add_argument('--drive',type=Path,required=True)
    parser.add_argument('--site',type=Path,required=True)
    parser.add_argument('--development-firmware',type=Path,required=True)
    parser.add_argument('--date',required=True)
    parser.add_argument('--source-note',default='')
    parser.add_argument('--development-name',default='')
    parser.add_argument('--runtime-firmware',type=Path)
    parser.add_argument('--change-note',default='')
    args=parser.parse_args()
    date=args.date
    label=calendar_date.fromisoformat(date).strftime('%d %B %Y').lstrip('0')
    page=args.site/'accelerator/picocart/multidemo'
    downloads=page/'downloads';downloads.mkdir(parents=True,exist_ok=True)
    excluded={'System Volume Information','$RECYCLE.BIN'}
    files=sorted((p for p in args.drive.rglob('*') if p.is_file() and p.relative_to(args.drive).parts[0] not in excluded),key=lambda p:p.as_posix().casefold())
    payload={p.relative_to(args.drive).as_posix():p.read_bytes() for p in files}
    has_fire256=all('Fireplace Sim 256.'+ext in payload for ext in ['dck','apc'])
    source_note=args.source_note or 'File-level snapshot of the PICOCART volume (F: at capture).'
    fire256_note='''
Fireplace Sim 256 is included alongside the original ECM version. It works with
the OpenSpand HDMI board (the next PicoVideo prototype). Compatible HDMI is
detected automatically and starts in 256 colours; VGA starts in ECM. V toggles
ECM/256 colours. Q/A selects a parameter, O/P adjusts it, Space stokes, S cycles
sound and H exits. The transient controls hide automatically. It uses the shared
v2.10 PicoCart firmware. Video-board firmware is separate; see:
https://jon0x0.github.io/ts2068/accelerator/picocart/fireplace-256.html
''' if has_fire256 else ''
    archive_name=f'PicoCart-Multi-Demo-{date}.zip'
    archive=downloads/archive_name
    with zipfile.ZipFile(archive,'w',zipfile.ZIP_DEFLATED,compresslevel=9) as z:
        for path in files:
            name=path.relative_to(args.drive).as_posix()
            info=zipfile.ZipInfo.from_file(path,arcname=name)
            info.compress_type=zipfile.ZIP_DEFLATED
            z.writestr(info,payload[name])
    with zipfile.ZipFile(archive) as z:
        assert z.testzip() is None
        assert set(z.namelist())==set(payload)
        assert all(z.read(n)==data for n,data in payload.items())
    # A changing drive must not silently produce a mixed or stale snapshot.
    current={p.relative_to(args.drive).as_posix():sha(p.read_bytes()) for p in args.drive.rglob('*') if p.is_file() and p.relative_to(args.drive).parts[0] not in excluded}
    assert current=={n:sha(b) for n,b in payload.items()},'Drive changed during capture'
    firmware_name='PicoCart_CPU_Fast_2.10_Experimental.uf2'
    runtime_source=args.runtime_firmware or args.site/'accelerator/ql/downloads'/firmware_name
    if runtime_source.resolve()!=(downloads/firmware_name).resolve():
        shutil.copyfile(runtime_source,downloads/firmware_name)
    development_name=args.development_name or f'PicoCart_2.10_Local_Updates_{date}_Experimental.uf2'
    if args.development_firmware.resolve()!=(downloads/development_name).resolve():
        shutil.copyfile(args.development_firmware,downloads/development_name)
    total=sum(map(len,payload.values()))
    carts=sorted(n for n in payload if n.lower().endswith('.dck') and '/' not in n)
    manifest={'archive_date':date,'timezone':'America/Denver','source_volume':source_note,
              'excluded_windows_metadata':['System Volume Information','$RECYCLE.BIN'],
              'file_count':len(payload),'uncompressed_bytes':total,'root_cartridge_count':len(carts),
              'files':{n:{'bytes':len(b),'sha256':sha(b)} for n,b in payload.items()},
              'downloads':{p.name:{'bytes':p.stat().st_size,'sha256':sha(p.read_bytes())} for p in [archive,downloads/firmware_name,downloads/development_name]},
              'development_firmware_source':'https://github.com/jon0x0/2068PicoCart/commit/688b4f464e94001777aa77348b58c6f5e32cd5a5'}
    (page/'manifest.json').write_bytes((json.dumps(manifest,indent=2)+'\n').encode('utf-8'))
    (page/'SHA256SUMS.txt').write_bytes(''.join(v['sha256']+'  downloads/'+n+'\n' for n,v in manifest['downloads'].items()).encode('utf-8'))
    (page/'CONTENTS-SHA256.txt').write_bytes(''.join(sha(b)+'  '+n+'\n' for n,b in payload.items()).encode('utf-8'))
    instructions=f'''What's on your PicoCart? Jumpstart your PicoCart content, a multi-demo.
Archive date: {label} (America/Denver)
Archive: {archive_name}
Content: {len(payload)} files, {len(carts)} root DCK cartridges, {total:,} bytes extracted.

Source: {source_note}
Windows System Volume Information and $RECYCLE.BIN are excluded. PicoCart's
hidden icon/metadata files and the original README.TXT are retained.

1. Back up your existing PICOCART files. Turn the TS2068 off.
2. For firmware: hold the RP2350 BOOTSEL button while connecting USB, then
   copy {firmware_name} to the bootloader drive. It restarts automatically.
   This is the shared v2.10 QL/C64 firmware; retain a matching installation.
   BOOTSEL is different from MENU. Do not copy the UF2 to normal PICOCART.
3. Reconnect normally. Extract the multi-demo ZIP to a temporary PC folder.
   Open that folder and copy its CONTENTS to the root of the PICOCART drive.
   Do not copy the outer extraction folder. Keep C64/ and QL/ intact; DCK/APC
   pairs stay together at the root. No compilation or renaming is required.
   F: was this PC's drive letter; use your actual PICOCART drive letter.
4. If replacing existing files, preserve your backup and copy matching pairs
   together. Do not format the drive. Firmware UF2s and this instructions
   file are separate downloads, not part of the content ZIP.
5. Wait for copying to finish, then safely eject PICOCART. This releases USB
   storage ownership for the emulators. With the Timex off, hold MENU while
   powering it on. Q/7 moves up, A/6 down, Enter/0 selects a cartridge.

Try C64AY, QL2068, Terrain Flight Demo, Fireplace Sim or VU-3D-PicoCartAccel.
The archive contains QL/QLChess.mdv; it does not add DEMO.MDV or BLANK.MDV.
C64 media and ROMs are already under C64/. Preserve their names and layout.
See the web page and linked per-demo guides for controls and display modes.
{fire256_note}

The separate Local Updates UF2 is an additional source-integration development
build, commit 688b4f4. It passed firmware/native/UF2 checks, but the complete
multi-demo snapshot has not been hardware-tested against that new build.
Both offered firmware profiles are experimental. No PicoVideo update is included.

Content files keep their existing authorship and licensing. The snapshot
does not relicense the included software.
'''
    if args.change_note:
        instructions+='\nContent update: '+args.change_note+'\n'
    instructions+='''
VU-3D-PicoCartAccel v0.14: B toggles Gouraud in the enhanced viewer.
V cycles ECM STD / ECM ULA+ / native highres / Mode 9, skipping unsupported
entries. Standard ECM works without ULA+. Hold 5-8 for continuous rotation;
M/R and N/F take one small step per press (Shift is finer). Replace both files.
'''
    (page/'INSTALL.txt').write_bytes(instructions.encode('utf-8'))
    rows=''.join(f'<tr><td><code>{html.escape(n)}</code></td><td>{len(b):,}</td></tr>' for n,b in payload.items())
    cart_list=''.join(f'<li><code>{html.escape(n)}</code></li>' for n in carts)
    body=f'''<!doctype html>
<html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<meta name="description" content="Jumpstart your TS2068 PicoCart: a dated multi-demo content archive, current firmware and simple installation instructions.">
<title>What's on your PicoCart? · Multi-demo jumpstart</title>
<style>
*{{box-sizing:border-box}}html{{color-scheme:dark;scroll-behavior:smooth}}body{{margin:0;background:#10151c;color:#edf2f8;font:17px/1.7 system-ui,sans-serif}}main{{max-width:1100px;margin:auto;padding:30px 24px 64px}}a{{color:#8de0ed;text-underline-offset:4px}}a:hover{{color:white}}nav{{display:flex;gap:12px 24px;flex-wrap:wrap;font-size:14px}}h1{{font-size:clamp(42px,7vw,76px);line-height:1.04;letter-spacing:-.05em;max-width:850px;margin:20px 0}}h2{{font-size:30px;line-height:1.25;margin:0 0 16px}}h3{{font-size:21px;line-height:1.3;margin:0 0 12px}}p,li{{color:#c5d0df}}.eyebrow{{font-size:12px;letter-spacing:.16em;text-transform:uppercase;color:#8de0ed}}.hero{{padding:48px 0 34px}}.lead{{font-size:23px;max-width:730px;margin:0 0 24px}}.stamp{{display:inline-block;border:1px solid #435b64;border-radius:99px;padding:7px 15px;color:#d7e8eb;font-size:14px}}.actions{{display:flex;gap:12px;flex-wrap:wrap;margin:24px 0 12px}}.button{{display:inline-block;border-radius:8px;background:#a8efdc;color:#0b2525;text-decoration:none;padding:13px 20px;font-weight:750}}.button:hover{{background:#d4fff3;color:#071a18}}.button.secondary{{background:#253542;color:#edf2f8;border:1px solid #526675}}.small{{font-size:14px;color:#a9baca}}.stats{{display:grid;grid-template-columns:repeat(3,1fr);border-block:1px solid #334354;margin:12px 0 38px;padding:22px 0;gap:20px}}.stats strong{{font-size:29px;display:block;color:#fff}}.stats span{{font-size:14px;color:#a9baca}}section{{margin:44px 0;scroll-margin-top:24px}}.cards{{display:grid;grid-template-columns:repeat(3,1fr);gap:18px}}.card{{background:#1a242e;border:1px solid #334354;border-radius:12px;overflow:hidden}}.card img{{display:block;width:100%;height:180px;object-fit:cover;image-rendering:pixelated}}.card .copy{{padding:20px}}.card p{{font-size:15px;margin:0}}.steps{{counter-reset:step;list-style:none;padding:0;display:grid;gap:16px}}.steps>li{{counter-increment:step;background:#19232d;border:1px solid #334354;border-radius:10px;padding:24px 24px 24px 78px;position:relative}}.steps>li:before{{content:counter(step);position:absolute;left:24px;top:22px;width:34px;height:34px;text-align:center;line-height:34px;border-radius:50%;background:#a8efdc;color:#102621;font-weight:800}}.steps p{{margin:8px 0}}.note{{background:#252a2b;border-left:3px solid #a8efdc;padding:14px 20px}}code{{font:.9em ui-monospace,monospace;overflow-wrap:anywhere}}pre{{overflow:auto;background:#090e14;padding:20px;border-radius:8px}}pre code{{overflow-wrap:normal}}.cols{{display:grid;grid-template-columns:1fr 1fr;gap:30px}}.cartlist{{padding-left:20px;columns:2;column-gap:30px;font-size:15px}}details{{background:#17212b;border:1px solid #334354;border-radius:10px;padding:18px 20px;margin:18px 0}}summary{{cursor:pointer;font-weight:650}}.table-wrap{{overflow:auto}}table{{border-collapse:collapse;width:100%;font-size:14px}}td,th{{padding:10px;border-bottom:1px solid #334354;text-align:left}}td:last-child,th:last-child{{text-align:right;white-space:nowrap}}footer{{font-size:14px;border-top:1px solid #334354;padding-top:24px;color:#a9baca}}.emulators{{grid-template-columns:repeat(2,minmax(0,1fr))}}.emulators .card img{{height:auto;aspect-ratio:8/5;object-fit:contain;background:#000}}.emulator-links{{display:flex;flex-wrap:wrap;gap:8px 20px;padding:16px 0}}.emulators .small{{font-size:13px}}.emulators .card img.c64-screen{{padding:24px;background:#8e8aff;aspect-ratio:auto}}@media(max-width:700px){{main{{padding:22px 17px 48px}}.hero{{padding-top:34px}}.cards,.cols,.emulators{{grid-template-columns:1fr}}.card img{{height:auto;max-height:280px;object-fit:contain;background:#080b10}}.stats{{gap:12px}}.stats strong{{font-size:24px}}.cartlist{{columns:1}}.steps>li{{padding:22px 18px 22px 65px}}.steps>li:before{{left:18px}}.lead{{font-size:20px}}}}
</style></head><body><main>
<nav aria-label="Main navigation"><a href="../../../">TS2068 projects</a><a href="../">PicoCart accelerator</a><a href="#install">Install</a><a href="#contents">Contents</a></nav>
<header class="hero"><p class="eyebrow">TS2068 + PicoCart · ready to explore</p><h1>What's on your<br>PicoCart?</h1><p class="lead">Jumpstart your PicoCart content,<br>a multi-demo.</p><span class="stamp">Archive date: <time datetime="{date}">{label}</time> · America/Denver</span>
<div class="actions"><a class="button" href="downloads/{archive_name}" download>Download the multi-demo ZIP</a><a class="button secondary" href="downloads/{firmware_name}" download>Experimental PicoCart firmware</a></div>
<p class="small">Content ZIP: {archive.stat().st_size/1024:.0f} KiB · Experimental v2.10 · Shared QL + C64 firmware · <a href="SHA256SUMS.txt">Download checksums</a></p></header>
<div class="stats"><div><strong>{len(carts)}</strong><span>cartridges at the root</span></div><div><strong>{len(payload)}</strong><span>files in this snapshot</span></div><div><strong>{total/1024:.0f} KiB</strong><span>extracted file data</span></div></div>
<p>A snapshot of the contents of the <strong>PICOCART drive (F:\\)</strong>, ready to copy with the same filenames and folders. Games, native ARM demos, a word processor, and C64 and QL emulation share one cartridge menu. No build tools required.</p>
<section aria-labelledby="explore"><h2 id="explore">A few places to start</h2><div class="cards">
<article class="card"><img src="../images/terrain-flight.png" alt="Terrain Flight demo running on the TS2068"><div class="copy"><h3>Fly over a landscape</h3><p>Load <strong>Terrain Flight Demo</strong> and explore the ARM accelerator. <a href="../#downloads">Demo guide</a></p></div></article>
<article class="card"><img src="../images/fireplace-sim.png" alt="Fireplace simulation with a stone surround"><div class="copy"><h3>Put a fire on the Timex</h3><p><strong>Fireplace Sim</strong> brings moving flames to the display. Its DCK and APC are already paired. <a href="../quickstart.html">PicoCart guide</a></p></div></article>
<article class="card"><img src="../images/vu3d-mode9.png" alt="VU-3D v0.14 wineglass with red Gouraud shading in Mode 9"><div class="copy"><h3>Make something in 3D</h3><p><strong>VU-3D v0.14:</strong> P → Picture, G → enhanced viewer, S → shaded surfaces. B toggles Gouraud. V cycles ECM STD → ECM ULA+ → highres → Mode 9, skipping unsupported modes. Tap C twice for red. Hold 5–8 to rotate (CAPS SHIFT for fine motion); M/R and N/F take small steps once per press. Q returns to Picture; Q again returns to the editor. Standard ECM works without ULA+.</p><p><a href="../vu3d.html">VU-3D guide and separate v0.14 download</a>. Select C64AY or QL2068 for a different machine.</p></div></article>
</div><p class="small">Images illustrate the demos; they are not a new hardware test of this archive. <a href="../../c64/">C64 controls</a> · <a href="../../ql/quickstart.html">QL controls</a>. PicoVideo is optional for the emulators; see their guides for display choices.</p></section>
<section id="emulators"><h2>Two more machines on your Timex</h2>
<div class="cards emulators">
<article class="card"><img src="../../ql/images/boot-smartfit.png" width="1024" height="384" alt="QL emulator boot screen with F1 Monitor and F2 TV choices"><div class="copy"><h3>QL emulator</h3><p>Choose <strong>QL2068</strong> from the PicoCart menu. At the QL startup prompt, <strong>Caps Shift + 1</strong> selects F1 Monitor and <strong>Caps Shift + 2</strong> selects F2 TV.</p><p class="emulator-links"><a href="../../ql/">QL emulator page</a><a href="../../ql/#keyboard-commands">QL keyboard documentation</a></p><p class="small">QL SmartFit boot-screen reference render from the project guide.</p></div></article>
<article class="card"><img class="c64-screen" src="images/c64-basic.png" width="640" height="400" alt="C64 emulator BASIC screen with a light-blue border, showing PRINT 2+2 and the result 4"><div class="copy"><h3>C64 emulator</h3><p>Choose <strong>C64AY</strong> from this archive to explore C64 BASIC and media. Hold <strong>Caps Shift + Symbol Shift</strong>, tap <strong>D</strong>, then release the keys to open the media menu.</p><p class="emulator-links"><a href="../../c64/">C64 emulator page</a><a href="../../c64/#keyboard-commands">C64 keyboard documentation</a></p><p class="small">C64 BASIC screen capture from the emulator development build.</p></div></article>
</div></section>
<section id="install"><h2>From download to cartridge menu</h2><ol class="steps">
<li><h3>Back up, then install firmware if needed</h3><p>Copy your existing PICOCART files to a safe folder on the PC and turn the Timex off. Keep a matching v2.10 installation if you already have one.</p><p>To update, hold the RP2350 <strong>BOOTSEL</strong> button while connecting USB. Copy <code>{firmware_name}</code> to the <strong>bootloader drive</strong>. PicoCart restarts after programming; reconnect normally if needed.</p><p><strong>BOOTSEL is not MENU.</strong> The UF2 goes on the bootloader drive, not the normal PICOCART data drive. Do not format PICOCART. This updates PicoCart only, not PicoVideo.</p></li>
<li><h3>Extract on the PC, copy the contents</h3><p>Right-click <code>{archive_name}</code> and choose <strong>Extract All…</strong> into a temporary PC folder. Open the extracted folder, select its contents, and copy them to the <strong>root of the normal PICOCART drive</strong>.</p><p>Copy the files and the <code>C64</code> and <code>QL</code> folders, <strong>not the outer extraction folder</strong>. Keep DCK/APC pairs together and preserve all filenames. If replacing matching files, keep your backup and replace each pair together.</p><p>Allow at least {total:,} bytes of file data plus filesystem space; existing files may use additional space. <code>F:</code> was this PC's drive letter—use the drive labeled PICOCART on yours.</p></li>
<li><h3>Eject, power up, choose a demo</h3><p>Wait for every file to finish copying, then <strong>safely eject PICOCART</strong> from the PC. This lets native storage services take ownership of the volume.</p><p>With the Timex off, hold PicoCart <strong>MENU</strong> while turning it on. Use <strong>Q / 7</strong> to move up, <strong>A / 6</strong> to move down, and <strong>Enter / 0</strong> to select a cartridge. Use the menu again on the next startup to switch.</p><p>Start with <code>Terrain Flight Demo</code>, <code>Fireplace Sim</code>, <code>C64AY</code> or <code>QL2068</code>. Follow the linked per-demo guides for keys and media selection.</p></li>
</ol><p><a href="INSTALL.txt" download>Save these instructions as text</a></p>
<div class="cols"><div><h3>The final layout</h3><pre><code>PICOCART/\n  C64AY.DCK\n  C64AY.APC\n  QL2068.DCK\n  QL2068.APC\n  Terrain Flight Demo.dck\n  Terrain Flight Demo.apc\n  …other root cartridges…\n  C64/\n    C64CORE.DAT\n    basic.rom\n    kernal.rom\n    char.rom\n    …C64 media…\n  QL/\n    QLChess.mdv</code></pre></div><div><h3>Keep the snapshot intact</h3><p>C64 ROMs, runtime data and software belong under <code>C64/</code>. Moving a C64 <code>.bin</code> to the root can make it appear as a Timex boot cartridge.</p><p>The QL folder in this snapshot contains <code>QLChess.mdv</code>. The separate QL starter guide also offers DEMO.MDV and BLANK.MDV; those are <strong>not</strong> added to this archive.</p><p>The original drive's README and hidden PicoCart icon/metadata files are retained. Only Windows system metadata folders are excluded.</p></div></div></section>
<section id="firmware"><h2>Experimental PicoCart firmware</h2><p>These are development builds, not official PicoCart releases.</p><p><strong>v2.10 CPU Fast</strong> is the experimental shared firmware identified in the <a href="../../ql/quickstart.html">current QL/C64 quickstart</a>. It supports both emulators; you do not need to reflash when switching between them. The download above is an exact copy of that published UF2.</p>
<details><summary>Newest source-integration build · optional experimental download</summary><p>The latest fork commit also brings together the extended memory/storage/PUSH APIs and USB overwrite/reload fixes. <a href="downloads/{development_name}" download>Download the Local Updates UF2</a>.</p><p>This build is stamped <code>accelerator-runtime-2.10-local-updates-experimental</code> and comes from <a href="https://github.com/jon0x0/2068PicoCart/commit/688b4f464e94001777aa77348b58c6f5e32cd5a5">firmware commit 688b4f4</a>. Firmware builds, native regressions and UF2 bounds checks passed. The full multi-demo snapshot has not been hardware-tested against this newly combined build. It is a separate development option, not a requirement for the shared v2.10 setup above.</p><p><a href="https://github.com/jon0x0/2068PicoCart/blob/feature/loadable-accelerator-abi2/docs/accelerator-current.md">Source, API and build instructions</a></p></details>
<p class="small">Both firmware profiles are experimental. The content ZIP contains drive files only; firmware stays a separate download so it cannot be mistaken for a cartridge or copied into the data volume.</p></section>
<section id="contents"><h2>Exactly what's in the archive</h2><p><strong>{label}</strong> snapshot · {len(payload)} files · {total:,} bytes before ZIP compression. No application files were renamed, replaced or added.</p><ul class="cartlist">{cart_list}</ul>
<details><summary>Full file inventory and sizes</summary><div class="table-wrap"><table><thead><tr><th scope="col">Path inside PICOCART</th><th scope="col">Bytes</th></tr></thead><tbody>{rows}</tbody></table></div></details>
<p><a href="manifest.json">Snapshot manifest</a> · <a href="CONTENTS-SHA256.txt">Per-file SHA-256 checksums</a> · <a href="SHA256SUMS.txt">ZIP and firmware checksums</a></p></section>
<footer><p>Multi-demo archive dated <time datetime="{date}">{label}</time> (America/Denver). Captured read-only from PICOCART; the source drive was not changed.</p><p>Included software retains its original authorship and licensing. This snapshot does not relicense its contents.</p><a href="../../../">Back to TS2068 projects</a> · <a href="https://github.com/jon0x0/2068PicoCart">Experimental PicoCart firmware</a></footer>
</main></body></html>'''
    if args.source_note:
        body=body.replace('A snapshot of the contents of the <strong>PICOCART drive (F:\\)</strong>',html.escape(source_note.rstrip('.')))
        change=args.change_note or 'The original snapshot files are preserved; the matching Fireplace Sim 256 DCK/APC pair has been added.'
        body=body.replace('No application files were renamed, replaced or added.',html.escape(change))
        body=body.replace('Captured read-only from PICOCART; the source drive was not changed.',html.escape(source_note)+' No physical drive was changed.')
    if has_fire256:
        body=body.replace('<img src="../images/fireplace-sim.png" alt="Fireplace simulation with a stone surround">','<img src="images/fireplace256.png" alt="Fireplace Sim 256 with shaded festive surround and flames contained below the mantel">')
        old='<h3>Put a fire on the Timex</h3><p><strong>Fireplace Sim</strong> brings moving flames to the display. Its DCK and APC are already paired. <a href="../quickstart.html">PicoCart guide</a></p>'
        new='<h3>Fireplace Sim in 256 colours</h3><p><strong>Fireplace Sim 256</strong> works with the OpenSpand HDMI board, the next PicoVideo prototype, and starts in 256 colours when HDMI is detected. <strong>V</strong> switches ECM/256 colours. Shaded stone, snowy windows and festive decoration surround controllable pixel flames.</p><p>Versions for both ECM_ULA+ and 256 color HDMI (Openspand) are included. <a href="../fireplace-256.html">Firmware, controls and parameters</a> · <a href="https://github.com/jon0x0/ts2068/releases/tag/fireplace-sim-256-v0.9">Additional release</a></p>'
        assert old in body;body=body.replace(old,new)
        body=body.replace('  Terrain Flight Demo.apc\n','  Terrain Flight Demo.apc\n  Fireplace Sim 256.dck\n  Fireplace Sim 256.apc\n')
        put=page/'images/fireplace256.png';put.parent.mkdir(exist_ok=True)
        shutil.copyfile(args.site/'accelerator/picocart/images/fireplace-mode9-scene-4.png',put)
    (page/'index.html').write_bytes(body.encode('utf-8'))
    print(json.dumps({'page':str(page),'files':len(payload),'cartridges':len(carts),'bytes':total,'zip_bytes':archive.stat().st_size,'date':date},indent=2))

if __name__=='__main__':main()
