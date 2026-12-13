"""Bundle the exact user-supplied PoeRedux GUI for private testing. No game edits."""
import argparse, hashlib, io, pathlib, struct, zipfile
EXPECTED="323f7f76d226f27b255f5ff12e8c7651abe0cb4772656fc447c0ba0243f803a4"
def pack(frontend, editor, output):
    frontend,editor,output=map(pathlib.Path,(frontend,editor,output))
    native=frontend.read_bytes(); payload=editor.read_bytes()
    if native[:2]!=b'MZ' or b'APMAP001' not in native or b'0.35-gui-preview' not in native or native[-16:-8]==b'APMAP001':
        raise ValueError('Expected unpacked matching v0.35 GUI preview frontend')
    if hashlib.sha256(payload).hexdigest()!=EXPECTED: raise ValueError('Editor does not match inspected input')
    if output.resolve() in (frontend.resolve(),editor.resolve()): raise ValueError('Do not overwrite inputs')
    buf=io.BytesIO()
    with zipfile.ZipFile(buf,'w',zipfile.ZIP_DEFLATED,compresslevel=5) as z: z.writestr('PoeRedux.exe',payload)
    data=buf.getvalue(); output.parent.mkdir(parents=True,exist_ok=True)
    output.write_bytes(native+data+struct.pack('<8sQ',b'APMAP001',len(data)))
    print(output, output.stat().st_size, hashlib.sha256(output.read_bytes()).hexdigest())
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('frontend');p.add_argument('editor');p.add_argument('output');a=p.parse_args();pack(a.frontend,a.editor,a.output)
