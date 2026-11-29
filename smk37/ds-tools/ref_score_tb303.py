#!/usr/bin/env python3
"""TB-303: the 590 reference score, the same scope and code as ref_score.py (P-Vox): audio IRQ own (fm1_alnk0_irq,
checker function-local) + USB prep (uac_render_start subtree) + synth (the per-sample render subtree), with the tree's
tools/fullpath_budget.py expansion (NEST 4, MAXD 4, divide x9) and the original target_budget.py
(sha 80f18ee7...e424, checked). Only the synth root changes: tb303_render (P-Vox: polivoks_render).
Also printed, for transparency (not the score): app_audio expanded as a root, i.e. the sequencer chunking loop in
the ISR with tb303_render inside it (the static rule then weighs the whole render one loop level deeper).
v1.4 (decision 3, Hans): the drum lane is its own budget line, OUTSIDE the 590 render score: drums_mix (the 8 ADPCM
voices + DRIVE, core 1's job; the same code runs on core 0 when core 1 is off) and tb_mix (core 0: DUCK, GATE, + the
drum bus, the soft limiter that left tb303_render), each expanded as its own root with the same rule.
v1.7: also printed, not in the 590: tbp_mix (the pad / chord synth) and tbd_job (core 1: drums_mix then tbp_mix)."""
import sys, importlib.util, pathlib
here = pathlib.Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location("fpb", here / "tools" / "fullpath_budget.py")
fpb = importlib.util.module_from_spec(spec); spec.loader.exec_module(fpb)
fpb.CHECKER = pathlib.Path("/workspace/fm1/audit/base/tests/target_budget.py")
tb, digest = fpb.load_checker()
dis = pathlib.Path(sys.argv[1])
funcs = fpb.parse_all(dis, tb)
entry = {ins[0][0]: n for n, ins in funcs.items() if ins}
irq = tb.cost(funcs["fm1_alnk0_irq"])["cost"]
usb, _ = fpb.expand_at("uac_render_start", 0, funcs, entry, tb, [], [], set())
syn, det = fpb.expand_at("tb303_render", 0, funcs, entry, tb, [], [], set())
aa = fpb.expand_at("app_audio", 0, funcs, entry, tb, [], [], set())[0] if "app_audio" in funcs else None
print(f"checker {fpb.CHECKER} sha256 {digest}")
print(f"dis {dis}")
for site, kind, callee, inh, added in det:
    if kind == "body": print(f"  synth part {site} inherit {inh} cost {added}")
print(f"IRQ own {irq}  USB prep {usb}  synth (tb303_render) {syn}")
print(f"SCORE {irq + usb + syn} = {irq} + {usb} + {syn}")
for root in ("drums_mix", "tb_mix"):
    if root in funcs:
        c = fpb.expand_at(root, 0, funcs, entry, tb, [], [], set())[0]
        print(f"DRUM LINE {root} {c}  (v1.4 separate budget line, not in the 590 score)")
    else:
        print(f"DRUM LINE {root} not found in the disassembly")
for root in ("tbp_mix", "tbd_job"):
    if root in funcs:
        c = fpb.expand_at(root, 0, funcs, entry, tb, [], [], set())[0]
        print(f"PAD LINE {root} {c}  (v1.7, not in the 590 score)")
    else:
        print(f"PAD LINE {root} not found in the disassembly")
print(f"(transparency, not the score) app_audio as root: {aa}  -> IRQ + USB + app_audio = {irq + usb + aa if aa is not None else None}")
