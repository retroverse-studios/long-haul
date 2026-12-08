"""M3: a world chosen, orbit, docking and the port, against the model.

    python3 tests/test_port.py          (make test)

From the start, docked at Tollgate: look at H-9, choose Tollgate, go into
orbit, read the two lines, choose LEAVE and come back with Tollgate still
chosen; dock, which is free since the ship is docked there already; leave
the port (the model's "leave"); go round again and dock, a day this time.
The ship's block and the day must be the model's game's after each step.
"""
from rig import GAL, GM, SEED, Rom, as_seen, report, ship, ship_of

ROOM_QUAD, ROOM_ORBIT, ROOM_PORT = 1, 2, 3


def ready(lab, room):
    return lab.z("room") == room and lab.z("clearing") == 0 and lab.z("qldirty") == 0 \
        and (room != ROOM_QUAD or lab.z("qstep") == 0)


def main():
    lab = Rom()
    gal = GAL.galaxy(SEED)
    g = GM.Game(SEED)
    home = g.docked
    r = []
    lab.boot()
    lab.press(fire=True)                 # look at H-9
    lab.until(lambda: ready(lab, ROOM_QUAD), 300, "H-9")
    q = gal[8][7]
    got = lab.text(lab.sym["KN_ROW"])
    r.append((got == as_seen(f"> {home.name} CAP 7 D0".ljust(24)), f"the quadrant offers Tollgate: \"{got}\""))

    lab.press(fire=True)                 # orbit
    lab.until(lambda: ready(lab, ROOM_ORBIT), 300, "orbit")
    l1, l2 = lab.text(lab.sym["ST_ROW"]), lab.text(lab.sym["KN_ROW"])
    r.append((l1 == as_seen("ORBIT TOLLGATE CAP 7".ljust(24)) and l2 == as_seen(">DOCK   LEAVE".ljust(24)),
              f"in orbit: \"{l1}\" / \"{l2}\""))
    r.append((lab.z("day") == 1, f"orbit costs nothing: day {lab.z('day')}"))

    lab.press("R")                       # LEAVE: back, Tollgate still chosen
    l2 = lab.text(lab.sym["KN_ROW"])
    lab.press(fire=True)
    lab.until(lambda: ready(lab, ROOM_QUAD), 300, "the quadrant again")
    r.append((l2 == as_seen(" DOCK  >LEAVE".ljust(24)) and lab.z("qsel") == 0,
              f"LEAVE: \"{l2}\", then the quadrant with qsel {lab.z('qsel')}"))

    lab.press(fire=True)                 # orbit, and dock: docked here already, so free
    lab.until(lambda: ready(lab, ROOM_ORBIT), 300, "orbit")
    lab.press(fire=True)
    lab.until(lambda: ready(lab, ROOM_PORT), 300, "the port")
    want = ship_of(g, 0)
    r.append((ship(lab) == want and lab.z("day") == g.day, f"docked at Tollgate, already there: day {lab.z('day')}, the model's {g.day}"))

    lab.press(fire=True)                 # leave the port
    g.act(("leave",))
    lab.until(lambda: ready(lab, ROOM_QUAD), 300, "the quadrant after the port")
    r.append((ship(lab) == ship_of(g, 0xFF), f"left the port: dock ${ship(lab)['dock']:02X}"))

    lab.press(fire=True)                 # round again, and dock: a day
    lab.until(lambda: ready(lab, ROOM_ORBIT), 300, "orbit")
    lab.press(fire=True)
    lab.until(lambda: ready(lab, ROOM_PORT), 300, "the port")
    g.act(("dock", home))
    r.append((ship(lab) == ship_of(g, 0) and lab.z("day") == g.day,
              f"docked again: day {lab.z('day')}, the model's {g.day}"))
    lab.frames(30)
    lab.finish(r)
    report(r)


if __name__ == "__main__":
    main()
