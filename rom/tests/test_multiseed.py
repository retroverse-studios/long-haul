"""Pass 2: multi-seed galaxy tables built dynamically into RAM banks 4 and 5.

    python3 tests/test_multiseed.py          (make test)

For four distinct 16-bit seeds ($ACE1, $0001, $1234, $BEEF):
- Poke the seed before dealing a new game (RESET), wait for boot/deal.
- Verify BANK_GAL (RAM bank 4): GAL_PORTMAP (all 32 bytes), GAL_NW_N (market
  world count), and every GAL_MKT entry (quadrant, index, kind, tech) match
  model.galaxy.markets(seed) exactly.
- Verify BANK_NAMES (RAM bank 5): every GAL_SYL entry decodes to the exact
  world name in model.galaxy.markets(seed).
- Verify SH_COIN matches seed ^ $5A5A.
- For seed $1234 (non-$ACE1), also verify job board generation (JbDock) and
  the market overlay (heard prices in MKP/MKG) match model.game.Game($1234),
  with every frame 262 lines and no out-of-bounds accesses.
"""
from rig import GAL, GM, Rom, as_seen, call, report
from model import market as M
from test_news import to_market

SEEDS = [0xACE1, 0x0001, 0x1234, 0xBEEF]
WRITTEN_PORTS = [e[1] for e in GAL.WRITTEN if e[3] is not None]


def decode_syl(b0, b1):
    if b0 & 0x80:
        return WRITTEN_PORTS[b0 & 0x7F]
    s = GAL.SYL[b0 & 31] + GAL.SYL[b1 & 31]
    if b0 & 0x20:
        s += GAL.SYL[b1 >> 5]
    return s


def deal_seed(lab, seed):
    """Return to Title (if in play), poke a 16-bit seed, and press SET OUT."""
    if lab.z("room") != lab.sym["ROOM_TITLE"]:
        lab.press(reset=True)
    lab.until(lab.title_ready, 200, f"title before seed ${seed:04X}")
    lab.poke("seed", seed & 0xFF)
    lab.poke("seed", seed >> 8, 1)
    lab.poke("hasgame", 0)
    lab.poke("tsel", 0)
    lab.press(fire=True)
    lab.until(lab.chart_ready, 900, f"deal seed ${seed:04X}")


def check_seed(lab, seed, r):
    deal_seed(lab, seed)
    gal = GAL.galaxy(seed)
    ms = GAL.markets(seed)
    b4 = lab.m.e3ram[lab.sym["BANK_GAL"]]
    b5 = lab.m.e3ram[lab.sym["BANK_NAMES"]]
    st = lab.m.e3ram[lab.sym["STATE"]]

    # Check SH_COIN matches seed ^ $5A5A
    coin = st[lab.sym["SHIP"] + lab.sym["SH_COIN"]] | (st[lab.sym["SHIP"] + lab.sym["SH_COIN"] + 1] << 8)
    r.append((coin == (seed ^ 0x5A5A), f"seed ${seed:04X}: coin ${coin:04X}, want ${seed ^ 0x5A5A:04X}"))

    # Check GAL_PORTMAP (32 bytes)
    pm_bad = []
    for i in range(32):
        y, half = i // 2, i % 2
        want = sum(0x80 >> k for k in range(8) if any(w.market for w in gal[y][half * 8 + k].worlds))
        got = b4[lab.sym["GAL_PORTMAP"] + i]
        if got != want:
            pm_bad.append(f"byte {i}: ${got:02X} != ${want:02X}")
    r.append((not pm_bad, f"seed ${seed:04X}: GAL_PORTMAP matches model" + ("" if not pm_bad else ": " + "; ".join(pm_bad[:3]))))

    # Check GAL_NW_N and every GAL_MKT + GAL_SYL entry
    n_at = lab.sym["GAL_NW_N"]
    got_n = b4[n_at] | (b4[n_at + 1] << 8)
    mkt_bad, name_bad = [], []
    mkt_at = lab.sym["GAL_MKT"]
    syl_at = lab.sym["GAL_SYL"]
    for i, w in enumerate(ms[:got_n]):
        gq = b4[mkt_at + 2 * i]
        gm = b4[mkt_at + 2 * i + 1]
        wq = w.wid >> 2
        wm = (w.wid & 3) | (w.kind << 2) | ((w.tech - 1) << 5)
        if gq != wq or gm != wm:
            if len(mkt_bad) < 3:
                mkt_bad.append(f"#{i}: ({gq},{gm:02X}) != ({wq},{wm:02X})")
        gname = decode_syl(b5[syl_at + 2 * i], b5[syl_at + 2 * i + 1])
        if gname != w.name and len(name_bad) < 3:
            name_bad.append(f"#{i}: {gname} != {w.name}")
    r.append((got_n == len(ms) and not mkt_bad and not name_bad,
              f"seed ${seed:04X}: {got_n}/{len(ms)} market worlds & names in banks 4-5 match model"
              + (f"; mkt {mkt_bad}" if mkt_bad else "")
              + (f"; names {name_bad}" if name_bad else "")))


def check_play_non_default(lab, seed, r):
    """Run market overlay and job board on a non-$ACE1 seed against the model."""
    deal_seed(lab, seed)
    st = lab.m.e3ram[lab.sym["STATE"]]
    hold = [2, 0, 1, 0, 0]
    for i, n in enumerate(hold):
        st[lab.sym["SHIP"] + lab.sym["SH_GOODS"] + i] = n
    day = 42
    lab.poke("day", day)
    lab.poke("day", 0, 1)
    frames, saw_scan = to_market(lab)
    g = GM.Game(seed)
    g.day = day
    g.goods = list(hold)
    charted = {(q & 15, q >> 4) for q in range(256)
               if st[lab.sym["CHARTED"] + (q >> 3)] & (0x80 >> (q & 7))}
    bad = []
    for x, y in sorted(charted):
        q = y * 16 + x
        got = st[lab.sym["MKP"] + q]
        gd = st[lab.sym["MKG"] + (q >> 1)] >> (4 * (q & 1)) & 15
        h = g.heard_market((x, y))
        want = 0 if h is None else h[0] + 128
        if got != want or (h and gd != h[1]):
            bad.append(f"{GAL.code(x, y)} {got}/{gd} != {h}")
    r.append((not bad and saw_scan,
              f"seed ${seed:04X}: market overlay ({len(charted)} charted quadrants) matches model in {frames} frames"
              + ("; " + "; ".join(bad[:3]) if bad else "")))

    # Also test JbDock on 20 worlds of this non-$ACE1 seed
    ms = GAL.markets(seed)
    jbad = []
    for w in ms[::14]:
        x, y = w.pos
        lab.poke("shipx", x)
        lab.poke("shipy", y)
        written = (w.wid & 3) == 3
        lab.poke("qsel", 0 if written else w.wid & 3)
        lab.poke("qr_flags", 8 if written else 0)
        st[lab.sym["BOARD"]] = 0
        lab.poke("jb_st", 0)
        for _ in range(80):
            lines = bool(st[lab.sym["BOARD"]] & 0x40)
            call(lab, "JbDock", lab.sym["SL_JOBS"])
            if lines and lab.z("jb_i") >= 32:
                call(lab, "JbDock", lab.sym["SL_JOBS"])
                break
        b = st[lab.sym["BOARD"]:lab.sym["BOARD"] + 10]
        got_wid = (b[8] | (b[9] << 8)) if (b[0] & 0x80) else None
        job = M.board(seed, w, day)
        want_wid = job.dest.wid if job else None
        if got_wid != want_wid:
            jbad.append(f"{w.name}: {got_wid} != {want_wid}")
    r.append((not jbad, f"seed ${seed:04X}: JbDock on {len(ms[::14])} worlds matches model"
              + ("; " + "; ".join(jbad[:3]) if jbad else "")))


def main():
    lab = Rom()
    lab.boot()
    r = []
    for seed in SEEDS:
        check_seed(lab, seed, r)
    check_play_non_default(lab, 0x1234, r)
    lab.finish(r)
    report(r)


if __name__ == "__main__":
    main()
