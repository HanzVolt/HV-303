#!/usr/bin/env python3
"""Drum-Step: the 590 reference score, same scope as the parent reports (fullpath_measure_f433.py, which is no longer
on the box): audio IRQ own (fm1_alnk0_irq, checker function-local) + USB prep (uac_render_start own) + synth
(polivoks_render subtree). Uses the tree's tools/fullpath_budget.py expansion (NEST 4, MAXD 4, divide x9) with the
original target_budget.py (sha 80f18ee7...e424, checked). Not a pass line; a static weighted instruction count."""
import sys, importlib.util, pathlib
here = pathlib.Path(__file__).resolve().parents[1] / "tree"   # (SMK folder: the tree is under tree/)
spec = importlib.util.spec_from_file_location("fpb", here / "tools" / "fullpath_budget.py")
fpb = importlib.util.module_from_spec(spec); spec.loader.exec_module(fpb)
fpb.CHECKER = pathlib.Path("/workspace/fm1/audit/base/tests/target_budget.py")
tb, digest = fpb.load_checker()
dis = pathlib.Path(sys.argv[1])
funcs = fpb.parse_all(dis, tb)
entry = {ins[0][0]: n for n, ins in funcs.items() if ins}
irq = tb.cost(funcs["fm1_alnk0_irq"])["cost"]
usb, _ = fpb.expand_at("uac_render_start", 0, funcs, entry, tb, [], [], set())
syn, det = fpb.expand_at("polivoks_render", 0, funcs, entry, tb, [], [], set())
c1, _ = fpb.expand_at("xf_c1_job", 0, funcs, entry, tb, [], [], set()) if "xf_c1_job" in funcs else (None, None)
print(f"checker {fpb.CHECKER} sha256 {digest}")
print(f"dis {dis}")
for site, kind, callee, inh, added in det:
    if kind == "body": print(f"  synth part {site} inherit {inh} cost {added}")
print(f"IRQ own {irq}  USB prep {usb}  synth {syn}  xf_c1_job {c1}")
print(f"SCORE {irq + usb + syn} = {irq} + {usb} + {syn}")
