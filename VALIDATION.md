# Offline market lab

Use these small cases to separate three different questions. Does a recipe parse? Does the published policy compute the intended result? Does the game actually use it? The first two can be checked with synthetic inputs and no game files. The last requires [independent runtime validation](docs/TESTING.md).

## 1. Check a competition recipe

Run `python -I -B check_example.py` from the repository root with Python 3.10+. Expect the synthetic example and four negative cases to pass. In [the recipe](examples/fl26economia.txt), cup 73 references division 71. At a hypothetical reference amount of 10,000 units, rates 10 and 25 per thousand translate to 100 and 250 units respectively. Changing the reference to 99 should fail because that division is absent. The checker tests references and ranges. It never books those amounts to a ledger.

## 2. Exercise the actual calculation and coaching policy

In an x64 Visual Studio Developer PowerShell with MSVC C11 support, run the following block from the root of a trusted checkout. It extracts the pure functions from [the valuation source](src/fl26valor.c), includes the [coaching policy](src/tec_politica.h), compiles a console test in a temporary folder and discards the generated files. It never loads a DLL. Keep assertions enabled. If a source boundary changes, review the extraction before adapting it.

~~~powershell
@'
from pathlib import Path
from tempfile import TemporaryDirectory
import subprocess

src = Path("src").resolve()
text = (src / "fl26valor.c").read_text(encoding="utf8")
fields = text[text.index("typedef struct {"):text.index("} vin_t;") + 8]
math_code = text[text.index("static float spline("):text.index("static void* bloco(")]
test = r"""
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include "fl26valor_params.h"
#include "tec_politica.h"
""" + fields + math_code + r"""
int main(void) {
    vin_t v = {0};
    int log_value;
    v.ovr = 70;
    v.idade = 23;
    v.pos = 6;
    assert(fl26_valor_calc(&v, &log_value) == 12026 && log_value == 14000);
    v.ancora = 100;
    assert(fl26_valor_calc(&v, &log_value) == 13290 && log_value == 14100);
    v.ancora = 0;
    v.idade = 30;
    assert(fl26_valor_calc(&v, &log_value) == 8909 && log_value == 13700);
    assert(fl26_valor_hype_mes(0, 60, 72, 70, 21, 0, 0) == 53);

    tec_liga league = {1, 1, 0.5f, 4,
        {{1,60,0,1},{2,50,0,1},{3,40,0,1},{4,80,0,1}}};
    tec_param params;
    tec_param_padrao(&params);
    params.p_pool = 1.0f;
    int country[] = {2,1};
    uint8_t free_flags[] = {1,1};
    uint32_t seed = 17, touched[8], pool_ids[] = {10,11};
    tec_mov moves[8];
    tec_res result;
    int n = tec_planejar(&league,1,country,free_flags,2,&seed,&params,
                         moves,8,&result,touched,8);
    assert(result.candidatos == 1 && n == 1 && moves[0].para == 4);
    assert(moves[0].pool == 1 && free_flags[0] && !free_flags[1]);
    assert(tec_conferir(moves,n,pool_ids) == 0);
    moves[1] = moves[0];
    assert(tec_conferir(moves,2,pool_ids) == 1);
    league.c[3].user = 1;
    free_flags[1] = 1;
    seed = 17;
    n = tec_planejar(&league,1,country,free_flags,2,&seed,&params,
                     moves,8,&result,touched,8);
    assert(result.candidatos == 0 && n == 0);
    puts("Valuation, monthly hype and coaching checks passed");
}
"""
with TemporaryDirectory() as folder:
    path = Path(folder)
    (path / "lab.c").write_text(test, encoding="utf8")
    subprocess.run(["cl", "/nologo", "/std:c11", "/utf-8", "/I" + str(src),
                    "lab.c"], cwd=path, check=True)
    subprocess.run([path / "lab.exe"], cwd=path, check=True)
'@ | python -I -B -
~~~

### Interpret the values

The [synthetic coefficients](src/fl26valor_params.h) give a log value of 7 + 0.1 × 70 = 14 at age 23 with neutral inputs. The calculator truncates exp(14) / 100 to 12,026. An anchor of 100 adds 0.1 to the logarithm. Resetting the anchor and advancing to age 30 activates a penalty of 0.1 for each year beyond 27. These are model units, separate from any negotiated transfer fee.

For monthly hype, satisfaction contributes 12 × (60 − 50) = 120 and two rating points at age 21 add 200. Missing ranking history contributes zero. Moving one sixth of the way from zero toward 320 gives 53 with integer division.

### Interpret the coaching decision

The league array is in finishing order. The strongest club finishes fourth instead of first. Its deficit is 4 − 1 − 1 + 1 = 3 after tolerance and the bottom-three adjustment. No other club qualifies. The example forces the free-agent branch to isolate country preference. The second free coach matches the league country, leaving the first one available. A duplicate destination returns error 1. Marking the underperforming club as user-controlled removes the only candidate.

## 3. Decide what remains unverified

A green run establishes arithmetic and policy behavior on these inputs. It cannot establish recruitment frequency, player acceptance, budget settlement, persistence or multi-season solvency. For a controlled follow-up, keep the same league and change one input per trial. Record the seed, candidate count, proposed moves, rejected moves and completed appointments separately. Compare the [known limitations](docs/KNOWN_ISSUES.md) before interpreting results. Keep private career files and research tables outside the repository.

[Club finance lab](FINANCE_LAB.md) covers ten assertions against the economy source.
