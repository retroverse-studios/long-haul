"""M3: the jobs board, against the model's market.board and game.Game.

    python3 tests/test_jobs.py          (make test)

First the board by itself: JbDock, a unit a call, as the orbit runs it, for every world with a
market on a spread of days. The job (or none) must be market.board's: the
world it goes to, units or a passenger, pay and day. No unit may take more
than the time the port gives it. JbTaken must hide a board taken from, in
its period only.

Then in play: docked at Tollgate, the JOB item's lines; take the job; the
held job's line and the hold's room; dock at its world by its day, and the
pay and experience are the model's.
"""
from rig import GAL, GM, SEED, Rom, as_seen, call, paged, report, ship, ship_of, shows
from model import market as M
from model import galaxy as G
import test_port as TP

JB_HELD, JB_DONE, JB_PASS = 0x80, 0x40, 0x01
BOARD_BUDGET = (48 - 2) * 64            # DOCK_TICKS, less two ticks for the call and the timer's step
LINE_BUDGET = (56 - 2) * 64             # LINE_TICKS


def state(lab):
    return lab.m.e3ram[lab.sym["STATE"]]


def put_world(lab, w, day):
    """The registers JbWork reads for world w on day."""
    x, y = w.pos
    lab.poke("shipx", x)
    lab.poke("shipy", y)
    written = w.wid & 3 == 3
    lab.poke("qsel", 0 if written else w.wid & 3)
    lab.poke("qr_flags", 8 if written else 0)
    lab.poke("day", day & 0xFF)
    lab.poke("day", day >> 8, 1)


def work(lab):
    """Docking's work, JbDock a unit a call, until it is done: the board, the
    job lines and the sums. The most cycles a unit of the board took, and a
    unit of the lines."""
    st = state(lab)
    b = lab.sym["BOARD"]
    st[b] = 0
    lab.poke("jb_st", 0)
    most = [0, 0]
    for _ in range(80):
        lines = bool(st[b] & JB_DONE)
        c = call(lab, "JbDock", lab.sym["SL_JOBS"])
        most[lines] = max(most[lines], c)
        if lines and lab.z("jb_i") >= 32:
            most[1] = max(most[1], call(lab, "JbDock", lab.sym["SL_JOBS"]))
            return most
    raise AssertionError("JbDock never finished")


def board(lab):
    st = state(lab)
    b = st[lab.sym["BOARD"]:lab.sym["BOARD"] + 10]
    if not b[0] & JB_HELD:
        return None
    return {"pass": bool(b[0] & JB_PASS), "units": b[1], "pay": b[2] | b[3] << 8,
            "due": b[4] | b[5] << 8, "place": b[6] | b[7] << 8, "wid": b[8] | b[9] << 8}


def of(job, ms):
    if job is None:
        return None
    return {"pass": job.passenger, "units": job.units, "pay": job.pay, "due": job.due,
            "place": ms.index(job.dest), "wid": job.dest.wid}


def job_lines(lab, job, ms):
    """The board's job lines in RAM bank 3 against the model's, each as its
    two pages of 24: the board's item, the job in full, and as held."""
    st = state(lab)
    code = f"{chr(65 + job.dest.pos[0])}-{job.dest.pos[1] + 1}"
    want = {4: paged(f"> JOB TO {code} CR {job.pay}", []),
            1: paged(f"TO {code} BY {job.due}", [(" ", job.dest.name)]),
            0: paged(f"> TO {code} BY {job.due}", [(" ", job.dest.name)])}
    bad = []
    for k, pages in want.items():
        at = lab.sym["JB_LINES"] + 48 * k
        got = bytes(st[at:at + 48]).decode("latin-1")
        if got != (pages + [" " * 24])[0] + (pages + [" " * 24])[1]:
            bad.append(f"line {k} \"{got}\", the model's {pages}")
    return bad


def boards(lab, r):
    ms = G.markets(SEED)
    bad, most, n, some = [], [0, 0], 0, 0
    lbad, long = [], 0
    for i, w in enumerate(ms):
        for day in (0, 7 + i % 5, 40 + i % 37, 700 + 3 * i):
            put_world(lab, w, day)
            most = [max(a, b) for a, b in zip(most, work(lab))]
            got, want = board(lab), of(M.board(SEED, w, day), ms)
            n += 1
            some += want is not None
            if got != want and len(bad) < 3:
                bad.append(f"{w.name} day {day}: {got}, the model's {want}")
            job = M.board(SEED, w, day)
            if job is not None:
                lbad += job_lines(lab, job, ms)[:1]
                long += len(f"TO J-13 BY {job.due} {job.dest.name}") > 24
    r.append((not bad, f"{n} boards ({some} with a job) are the model's" + ("" if not bad else ": " + "; ".join(bad))))
    r.append((not lbad and long > 0, f"their job lines, in pages, are the model's ({long} past 24 letters)"
              + ("" if not lbad else ": " + "; ".join(lbad[:3]))))
    r.append((most[0] <= BOARD_BUDGET and most[1] <= LINE_BUDGET,
              f"a unit of docking's work takes at most {most[0]} cycles for the board, of {BOARD_BUDGET}, "
              f"and {most[1]} for the lines, of {LINE_BUDGET}"))

    # Verify TAKEN_P initializes to $FFFF and period-0 taking tracks multiple worlds + A-1 cleanly
    st = state(lab)
    tp = st[lab.sym["TAKEN_P"]] | (st[lab.sym["TAKEN_P"] + 1] << 8)
    r.append((tp == 0xFFFF, f"TAKEN_P initializes to ${tp:04X} (want $FFFF)"))
    p0_worlds = [w for w in ms if M.board(SEED, w, 1)]
    w0, w1 = p0_worlds[0], p0_worlds[1]
    put_world(lab, w0, 1)
    work(lab)
    call(lab, "JbTake", lab.sym["SL_JOBS"])
    put_world(lab, w1, 1)
    work(lab)
    call(lab, "JbTake", lab.sym["SL_JOBS"])
    put_world(lab, w0, 2)
    work(lab)
    h0 = board(lab) is None
    put_world(lab, w1, 2)
    work(lab)
    h1 = board(lab) is None
    r.append((h0 and h1, f"period-0 takes track multiple boards ({w0.name} hidden {h0}, {w1.name} hidden {h1})"))
    for k in range(lab.sym["JOBS"], lab.sym["STATE_END"]):
        st[k] = 0
    st[lab.sym["TAKEN_P"]] = 0xFF
    st[lab.sym["TAKEN_P"] + 1] = 0xFF

    w = next(w for w in ms if M.board(SEED, w, 12))      # taken: hidden, in its period only
    st = state(lab)
    put_world(lab, w, 12)
    work(lab)
    call(lab, "JbTake", lab.sym["SL_JOBS"])
    held = st[lab.sym["JOBS"]] & JB_HELD
    work(lab)
    hidden = board(lab) is None
    put_world(lab, w, 13)
    work(lab)
    same = board(lab) is None
    put_world(lab, w, 18)
    work(lab)
    back = board(lab) == of(M.board(SEED, w, 18), ms)
    r.append((held and hidden and same and back,
              f"taken at {w.name}: held {bool(held)}, gone {hidden} and the next day {same}, a new board in the next period {back}"))
    for k in range(lab.sym["JOBS"], lab.sym["STATE_END"]):
        st[k] = 0


def play(lab, r):
    """Docked at Tollgate (test_port's start), a job taken and delivered: one
    whose line is long, so the held line turns its pages."""
    gal = GAL.galaxy(SEED)
    g = GM.Game(SEED)
    home = g.docked
    lab.boot()
    lab.press(fire=True)
    lab.until(lambda: TP.ready(lab, TP.ROOM_QUAD), 300, "H-9")
    lab.press(fire=True)
    lab.until(lambda: TP.ready(lab, TP.ROOM_ORBIT), 300, "orbit")
    def held_line(j):
        return f"> TO {chr(65 + j.dest.pos[0])}-{j.dest.pos[1] + 1} BY {j.due} {j.dest.name}"
    day = next(d for d in range(1, 999) if M.board(SEED, home, d)   # a day whose board has a job
               and len(held_line(M.board(SEED, home, d))) > 24)
    lab.poke("day", day)                 # whose line is long: two pages
    g.day = day
    lab.press(fire=True)                 # dock: free, docked here already
    p = TP.Port(lab, g, r)
    lab.until(p.ready, 600, "the port")
    job = M.board(SEED, home, g.day)
    code = f"{chr(65 + job.dest.pos[0])}-{job.dest.pos[1] + 1}"
    p.go(TP.PI_JOB)
    want = f"> JOB TO {code} CR {job.pay}"
    r.append((p.lines()[1] == as_seen(want.ljust(24)), f"the board: \"{p.lines()[1]}\", the model's {job}"))
    lab.press(fire=True)
    lab.until(p.ready, 300, "the job in full")
    l1, l2 = p.lines()
    what = "PASSENGER" if job.passenger else f"{job.units} UNITS"
    w1, w2 = paged(f"TO {code} BY {job.due}", [(" ", job.dest.name)]), f"{what} CR {job.pay}"
    r.append((shows(l1, w1) and l2 == as_seen(w2.ljust(24)), f"in full: \"{l1}\" / \"{l2}\", the model's {w1}"))
    lab.press(fire=True)
    lab.until(p.ready, 300, "taken")
    g.act(("take",))
    r.append((len(g.jobs) == 1 and lab.z("pitem") != TP.PI_JOB, f"taken, and the board's item gone: item {lab.z('pitem')}"))
    p.same("the job aboard")             # the hold's room counts its units
    p.go(TP.PI_JOB + 1)
    want = paged(f"> TO {code} BY {job.due}", [(" ", job.dest.name)])
    pages, seen, odd = {as_seen(w) for w in want}, set(), []
    for _ in range(300):                 # its pages in turn, as a road sign's (a line
        lab.frame()                      # being drawn again may show one half of each)
        got = p.lines()[1]
        if got in pages:
            seen.add(got)
        elif not any(got[:12] == a[:12] for a in pages) or not any(got[12:] == a[12:] for a in pages):
            odd.append(got)
    r.append((seen == pages and not odd, f"held: {sorted(seen)}, the model's {want}" + (f"; odd {odd[:2]}" if odd else "")))

    p.go(TP.PI_LEAVE)                    # to its world, put there, and dock
    lab.press(fire=True)
    g.act(("leave",))
    lab.until(lambda: TP.ready(lab, TP.ROOM_QUAD), 300, "the quadrant")
    lab.back()
    dest = job.dest
    lab.look(*dest.pos)
    g.pos = dest.pos
    sel = next(i for i, v in enumerate(gal[dest.pos[1]][dest.pos[0]].worlds) if v is dest) \
        if hasattr(gal[dest.pos[1]][dest.pos[0]], "worlds") else None
    for _ in range(sel or 0):
        lab.press("R")
    lab.press(fire=True)
    lab.until(lambda: TP.ready(lab, TP.ROOM_ORBIT), 300, "orbit at the job's world")
    lab.press(fire=True)
    g.act(("dock", dest))
    lab.until(p.ready, 600, "the job's port")
    got = ship(lab)
    r.append((got == ship_of(g, got["dock"]) and lab.z("day") == g.day,
              f"delivered at {dest.name}: CR {got['credit']} XP {got['xp']}, the model's {g.credit} {g.xp}"
              + f", day {lab.z('day')}, the model's {g.day}"))


def main():
    lab = Rom()
    r = []
    lab.boot()
    boards(lab, r)
    for ok, what in r:
        print(("ok   " if ok else "FAIL ") + what)
    lab = Rom()
    try:
        play(lab, r)
    except Exception:
        for ok, what in r[2:]:
            print(("ok   " if ok else "FAIL ") + what)
        print("slice", lab.m.e3slice, "room", lab.z("room"), "pstep", lab.z("pstep"), "jb_st", lab.z("jb_st"))
        raise
    lab.frames(30)
    lab.finish(r)
    report(r)


if __name__ == "__main__":
    main()
