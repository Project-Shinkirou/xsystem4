"""Create an independent v2 manifest. A diagnostic directory is never zipped."""
import argparse, hashlib, json, pathlib, zipfile
p = argparse.ArgumentParser()
p.add_argument('directory',type=pathlib.Path)
p.add_argument('--diagnostic',action='store_true')
args=p.parse_args()
root=args.directory
lib='shinki_emu_xsystem4.dll'
assert (root/lib).is_file()
if not args.diagnostic:
    for f in ('xsystem4.exe','shaders','fonts','COPYING'):
        if not (root/f).exists(): raise SystemExit('Missing '+f)
files=[]
for f in sorted(root.rglob('*')):
    if f.is_symlink(): raise SystemExit('No links in package')
    if f.is_file() and f!=root/'core.json':
        files.append(dict(path=f.relative_to(root).as_posix(),sha256=hashlib.sha256(f.read_bytes()).hexdigest()))
manifest=dict(schema='shinki.emu.core_package.v2',plugin_id='xsystem4',library=lib,
    version='0.1.0',abi='shinki.emu.native.c.v4',files=files,
    runtime=dict(display_name='xsystem4',target='x86_64-pc-windows-msvc',
        android_context='optional',implementations=[dict(plugin_id='xsystem4',family_id='system4')]))
(root/'core.json').write_text(json.dumps(manifest,indent=2)+'\n',encoding='utf8')
if not args.diagnostic:
    with zipfile.ZipFile(root.with_suffix('.zip'),'w',zipfile.ZIP_DEFLATED) as z:
        for name in ['core.json']+[item['path'] for item in files]: z.write(root/name,name)
