"""Exercise three pure finance functions directly from the public C source."""
from pathlib import Path
import subprocess
import tempfile

code = (Path(__file__).resolve().parent / "src/fl26economia.c").read_text(encoding="utf8")
block = code[code.index("static int clamp_i("):code.index("static uint32_t user_club(")]
if block.count("__declspec(dllexport)") != 3:
    raise SystemExit("Review the finance function boundaries")
program = "#include <stdint.h>\n#include <math.h>\n#include <assert.h>\n"
program += block.replace("__declspec(dllexport)", "")
program += """
int main(void) {
    int32_t tv, sponsor, t2, s2;
    assert(fl26_economia_ancora(5500, 550, 2000) == 8000);
    assert(fl26_economia_ancora(5500, 550, 9500) == 3000);
    assert(fl26_economia_ancora(5500, 0, 1000) == 0);
    fl26_economia_receita(8000, 0, &tv, &sponsor);
    assert(tv == 4400 && sponsor == 3600);
    fl26_economia_receita(8000, 1, &tv, &sponsor);
    assert(tv == 5060 && sponsor == 5580);
    fl26_economia_receita(8000, 4, &tv, &sponsor);
    fl26_economia_receita(8000, 8, &t2, &s2);
    assert(tv == t2 && sponsor == s2);
    assert(fl26_economia_mes_ia(0, 10000, 200, 5500) == 208);
    assert(fl26_economia_mes_ia(0, 10000, 200, 8011) == 0);
    assert(fl26_economia_mes_ia(-10000, 10000, 200, 9000) == -10000);
    assert(fl26_economia_mes_ia(15000, 10000, 200, 5500) == 15000);
    return 0;
}
"""
with tempfile.TemporaryDirectory() as tmp:
    path = Path(tmp).resolve()
    (path / "finance.c").write_text(program, encoding="utf8")
    subprocess.run(["cl", "/nologo", "/std:c11", "/UNDEBUG", "finance.c"], cwd=path, check=True)
    subprocess.run([str(path / "finance.exe")], cwd=path, check=True)
print("Ten finance assertions passed")
