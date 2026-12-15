"""Build private local modules. Inputs stay on the developer's machine."""
from pathlib import Path
import hashlib
import re
import subprocess
import sys

if len(sys.argv) != 5:
    sys.exit("build.py FL_2027.exe upstream_clone zig.exe new_output_directory")
game, repo, zig, out = map(Path, sys.argv[1:])
data = game.read_bytes()
if hashlib.sha256(data).hexdigest() != "b95b754394cc03e81c43038fd5dc6a47ca0f00f524694c89859d32ffac2be57b":
    sys.exit("Unsupported executable")
out = out.resolve()
out.mkdir()
for name, sha in [("fl26savedir.h","0814da2167ab8b0b343cc193f8b4ee47d5da981c")]:
    raw = subprocess.check_output(["git", "-C", str(repo), "cat-file", "blob", sha])
    (out/name).write_bytes(raw)
for f in Path("src").iterdir():
    if f.suffix not in (".c",".h",".lua"):
        continue
    def local(m):
        i,n = map(int,m.groups())
        b = data[i:i+n]
        if len(b)!=n:
            raise ValueError(f.name)
        return b.hex() if f.suffix==".lua" else ",".join(f"0x{x:02x}" for x in b)
    result = re.sub(r"@LOCAL_(\d+)_(\d+)@",local,f.read_text(encoding="utf8"))
    (out/f.name).write_text(result,encoding="utf8")
for f in sorted(out.glob("*.c")):
    subprocess.run([str(zig.resolve()),"cc","-shared","-target","x86_64-windows-gnu","-O2","-s",f.name,"-lkernel32","-o",f.stem+".dll"],cwd=out,check=True)
    print(f.stem)
