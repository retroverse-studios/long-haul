"""The model's tests: python3 -m pytest model"""
import os
import sys

from . import galaxy as G
from . import game as GM
from . import log as L
from . import market as M
from . import players as P
from . import rng

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "m0", "galaxy", "tools"))


def test_register_steps_back():
    s = rng.START
    for _ in range(2000):
        assert rng.back(rng.step(s)) == s
        s = rng.step(s)


def test_galaxy_is_the_test_roms():
    """The quadrants are the ones m0/galaxy walks (its tools/galaxy.py)."""
    import galaxy as T
    for q in (0, 1, 119, 120, 255):
        assert rng.quadrant_state(T.SEED, q) == T.state(q)


def test_written_worlds_are_placed():
    g = GM.Game(7)
    for c, name, tier, *_ in G.WRITTEN:
        w = G.written_world(g.seed, name)
        assert G.code(*w.pos) == c and w.tier == tier
    assert all(not G.quadrant(g.seed, p).worlds for p in G.BLIND)


def test_the_world_is_a_function_of_the_day():
    g = GM.Game(11)
    w = g.docked
    seen = [M.price(g.seed, w, M.MEDICINE, d) for d in range(1, 60)]
    again = [M.price(g.seed, w, M.MEDICINE, d) for d in range(1, 60)]
    assert seen == again and len(set(seen)) > 3


def test_news_is_as_old_as_the_distance():
    g = GM.Game(5)
    g.lit = set()
    far = [m for m in G.markets(g.seed) if G.dist(m.pos, g.pos) == 6][0]
    assert g.delay(far.pos) == 6
    g.day = 40
    for gd in range(M.N_GOODS):
        p, k = g.known_price(far, gd)
        assert k == 6 and p == M.price(g.seed, far, gd, 34)


def test_lit_beacons_bring_news_sooner():
    """A beacon only helps with another one near the ship: the news crosses
    between them in a day, where the trip would take much longer."""
    g = GM.Game(5)
    far = (15, 15)
    g.lit = set()
    slow = g.delay(far)
    g.lit = {(15, 14), G.parse("J-9")}
    assert g.delay(far) < slow


def test_selling_lowers_the_price_for_a_while():
    g = GM.Game(3)
    w = [m for m in G.markets(g.seed) if M.trades(m, M.GRAIN)[1]][0]
    before = M.price(g.seed, w, M.GRAIN, 50)
    after = M.price(g.seed, w, M.GRAIN, 50, [(w.wid, M.GRAIN, 12, 50)])
    later = M.price(g.seed, w, M.GRAIN, 50 + M.IMPACT_DAYS, [(w.wid, M.GRAIN, 12, 50)])
    assert after < before and later == M.price(g.seed, w, M.GRAIN, 50 + M.IMPACT_DAYS)


def test_leaving_orbit_returns_to_the_quadrant():
    g = GM.Game(3)
    w = g.docked
    g.act(("leave",))
    assert g.docked is None and g.day == 1
    assert g.allowed(("dock", w))
    g.act(("dock", w))
    assert g.docked is w and g.day == 2


def test_an_overdue_job_is_lost_and_frees_the_hold():
    g = GM.Game(3)
    j = M.Job(g.docked, g.docked, 5, 100, g.day - 1, False)
    g.jobs = [j]
    assert g.hold_used() == 5
    g.act(("leave",))
    assert not g.jobs and g.hold_used() == 0


def test_allowed_agrees_with_legal():
    """The quick check must give the same answer as the full scan."""
    g = GM.Game(17)
    p = P.Story(17)
    for _ in range(400):
        if g.over:
            break
        legal = g.legal()
        assert legal and all(g.allowed(a) for a in legal), (g.day, legal)
        g.act(p.choose(g))


def test_the_same_seed_is_the_same_game():
    a = P.play(21, P.Story, days=300)
    b = P.play(21, P.Story, days=300)
    assert a.log == b.log and a.day == b.day and a.credit == b.credit


def test_the_story_can_be_finished():
    found = sum(P.play(seed, P.Story, days=800).over == GM.FOUND for seed in range(1, 31))
    assert found >= 25, found


def test_log_round_trip_and_refusals():
    seen = 0
    for seed in range(1, 6):
        g = GM.Game(seed)
        p = P.Story(seed)
        while not g.over and g.day < 300:
            if L.can_log(g):
                c = L.code(g)
                assert len(c.split()) == 7 and len(c) == 34
                r = L.restore(c)
                assert r is not None
                assert (r.pos, r.docked.wid, r.day, r.fuel, r.hull, r.goods, r.up, r.flags, r.rep, r.lit) == \
                       (g.pos, g.docked.wid, g.day, g.fuel, g.hull, g.goods, g.up, g.flags, g.rep, g.lit)
                assert r.credit == g.credit // 10 * 10 and r.xp == min(g.xp, L.XP_MAX)
                assert r.price(r.docked, M.GRAIN) == M.price(g.seed, g.docked, M.GRAIN, g.day)
                bad = c[:5] + L.ALPHABET[(L.ALPHABET.index(c[5]) + 1) % 32] + c[6:]
                assert L.read(bad) is None
                seen += 1
            g.act(p.choose(g))
    assert seen > 10


def test_log_keeps_a_late_day():
    g = GM.Game(3)
    g.day = 1500                    # past what 10 bits held
    assert L.restore(L.code(g)).day == 1500


def test_what_the_cartridge_must_keep_is_small():
    g = P.play(9, P.Trader, days=200)
    assert len(g.impacts) <= GM.MAX_IMPACTS and len(g.jobs) <= GM.MAX_JOBS


def test_a_shortage_runs_its_days():
    seed = 7
    for w in G.markets(seed)[:40]:
        for gd in range(M.N_GOODS):
            run = 0
            for day in range(0, 400):            # day 0: a run there may have begun before
                if M.shortage(seed, w, gd, day):
                    run += 1
                elif run and day - run > 0:
                    assert run >= M.SHORT_DAYS, (w.name, gd, day, run)
                    run = 0
                else:
                    run = 0


def test_old_news_can_lose():
    """For every good, the dearest a world asks is above the least one pays."""
    seed = 5
    for gd in range(M.N_GOODS):
        asks, pays = [], []
        for w in G.markets(seed):
            sells, buys = M.trades(w, gd)
            for day in range(1, 200, 4):
                (asks if sells else pays if buys else []).append(M.price(seed, w, gd, day))
        assert max(asks) > min(pays), (M.GOODS[gd], max(asks), min(pays))


def test_the_price_moves_as_a_sale_goes():
    g = GM.Game(2)
    w = next(m for m in G.markets(g.seed) if M.trades(m, M.ORE)[1])
    p = M.price(g.seed, w, M.ORE, 40)
    assert M.trade(g.seed, w, M.ORE, M.IMPACT_STEP, 40) == M.IMPACT_STEP * p
    assert M.trade(g.seed, w, M.ORE, 12, 40) < 12 * p
    assert M.trade(g.seed, w, M.ORE, 12, 40, selling=False) > 12 * p


def test_the_log_refuses_what_no_game_reaches():
    g = GM.Game(4)
    good = L.fields(g)
    assert L.read(L.encode(good)) is not None
    for k, v in [("drive", 3), ("credit", 8000), ("fuel", 25),
                 ("hull", 0), ("flags", 0b101), ("beacons", 0), ("day", 0)]:
        bad = dict(good, **{k: v})
        assert L.read(L.encode(bad)) is None, k
    w = next(i for i, x in enumerate(g.quad().worlds) if not x.market) if \
        any(not x.market for x in g.quad().worlds) else None
    if w is not None:
        assert L.read(L.encode(dict(good, slot=w))) is None


def test_reading_a_log_twice_deals_new_coins():
    g = GM.Game(6)
    c = L.code(g)
    a, b = L.restore(c, noise=17), L.restore(c, noise=200)
    assert [a.coin.rand8() for _ in range(4)] != [b.coin.rand8() for _ in range(4)]


def test_a_board_gives_one_job_until_it_turns_over():
    for seed in range(1, 40):
        g = GM.Game(seed)
        if not g.allowed(("take",)):
            continue
        g.act(("take",))
        g.jobs = []                                 # as if delivered at once
        assert not g.allowed(("take",))
        return
    raise AssertionError("no board with a job to take")


def test_the_news_overlay_is_fresh_near_the_beacons():
    g = GM.Game(5)
    assert g.fresh(g.pos)
    far = (15, 15)
    assert g.delay(far) > GM.NEWS_FRESH and not g.fresh(far)


def test_the_market_overlay_needs_cargo_and_a_buyer():
    g = GM.Game(3)
    buyers = [m for m in G.markets(g.seed) if M.trades(m, M.GRAIN)[1]]
    assert g.heard_market(buyers[0].pos) is None          # an empty hold
    g.goods[M.GRAIN] = 5
    m, gd, pr = g.heard_market(buyers[0].pos)
    assert gd == M.GRAIN and m == pr - M.BASE[M.GRAIN]
    assert pr == g.known_price(buyers[0], M.GRAIN)[0] or len(g.quad(buyers[0].pos).worlds) > 1


def test_low_harbour_is_a_drift_yard():
    g = GM.Game(rng.START)
    lh = G.written_world(g.seed, "LOW HARBOUR")
    assert lh.kind == G.YARD and lh.tech == 6 and lh.power == "drift"
    g.rep["concord"] = 0
    g.pos, g.docked, g.credit = lh.pos, lh, 5000
    assert g.can_dock(lh)
    for what in ("tank", "hold", "shield", "gun", "drive", "scanner"):
        assert g.allowed(("upgrade", what)), what


def test_drift_route_finishes_without_concord():
    """Once Concord ports are shut (rep_c = 0), Low Harbour and Saltmarch
    still carry the captain through the rest of the search."""
    g = GM.Game(rng.START)
    g.flags.update({"log", "lastport"})
    g.rep["concord"] = 0
    g.rep["drift"] = 3
    g.docked = None
    p = P.Story(g.seed)
    for _ in range(20000):
        if g.over or g.day >= 1500:
            break
        g.act(p.choose(g))
    assert g.over == GM.FOUND and g.rep["concord"] == 0


def test_scanner_reveals_prices_and_signals():
    g = GM.Game(7)
    home = g.docked
    g.act(("leave",))
    basic = g.scan_world(home)
    assert basic["prices"] is None and basic["kind"] == home.kind
    assert g.allowed(("scan", home))
    g.act(("scan", home))
    assert not g.allowed(("scan", home))
    g.up["scanner"] = 1
    detailed = g.scan_world(home)
    assert detailed["prices"] and all(detailed["prices"][k] == g.price(home, k) for k in detailed["prices"])
    marrow = G.written_world(g.seed, "MARROW")
    assert "SHIELDS" in g.scan_world(marrow)["signal"]


def test_relight_cinder_and_early_lantern():
    g = GM.Game(5)
    g.docked = None
    g.pos = G.CINDER_POS
    g.goods[M.PARTS] = 2
    assert g.allowed(("relight",))
    rep_d = g.rep["drift"]
    g.act(("relight",))
    assert G.CINDER_POS in g.lit and g.goods[M.PARTS] == 0
    assert g.rep["drift"] == max(0, rep_d - 1)
    assert (0, 11) in g.charted
    # Relighting Lantern Reach early avoids paying parts again on spine waypoint 4
    g.pos = G.LANTERN_POS
    g.goods[M.PARTS] = 2
    g.act(("relight",))
    assert G.LANTERN_POS in g.lit and g.goods[M.PARTS] == 0
    g.flags.update({"log", "lastport", "follower1"})
    assert g.allowed(("spine",))
    g.act(("spine",))
    assert "beacon" in g.flags


def test_lantern_reach_early_news():
    g = GM.Game(5)
    g.day = 40
    near = G.LANTERN_POS
    edge = (G.LANTERN_POS[0] - 2, G.LANTERN_POS[1])
    outside = (G.LANTERN_POS[0] - 3, G.LANTERN_POS[1])
    assert g.delay(near) >= 0
    g.lit.add(G.LANTERN_POS)
    assert g.delay(near) == -1 and g.seen_day(near) == 41 and g.fresh(near)
    assert g.delay(edge) == -1 and g.seen_day(edge) == 41
    assert g.delay(outside) >= 0
    assert g.delay(G.BLIND_HEART) >= 0


def test_waypoint_hints_for_early_visits():
    g = GM.Game(9)
    for name in ("MARROW", "LANTERN REACH", "CINDER", "LAST LIGHT", "THRESHOLD"):
        w = G.written_world(g.seed, name)
        assert g.waypoint_hint(w.pos), name
