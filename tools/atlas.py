"""The Astronomy Book: the whole galaxy of one seed as a webpage.

    python3 tools/atlas.py                       # docs/atlas.html, the default seed
    python3 tools/atlas.py --seed 4660 --out docs/atlas-4660.html
    python3 tools/atlas.py --inline OUT.html     # the same page for a frame: no background of its own

Everything comes from the model (model/), so the page shows the galaxy the
cartridge builds from the same seed: 16 by 16 quadrants, what is in each,
the written worlds over them, the beacons and the blind spot. The chart on
the 2600 shows these quadrants in colour and has no room for names; this
page has room for everything, and is the reference while the chart is built
and the manual's chart is drawn.
"""
import argparse
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.join(HERE, "..")
sys.path.insert(0, ROOT)
from model import galaxy as G      # noqa: E402
from model import game as GM       # noqa: E402
from model import market as M      # noqa: E402
from model import rng              # noqa: E402

PAGE = r"""<!doctype html>
<html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Long Haul: the astronomy of seed $__SEED__</title>
<style>
__ROOT__
*{box-sizing:border-box}
__BODY__
.wrap{max-width:__WIDTH__;margin:0 auto}
h1{font-size:20px;margin:0 0 4px;font-weight:600}
h2{font-size:12px;margin:22px 0 8px;color:var(--dim);text-transform:uppercase;letter-spacing:.1em;font-weight:500}
.sub{color:var(--dim);margin:0 0 14px}
.sub b{color:var(--foreground);font-weight:500}
.bar{display:flex;flex-wrap:wrap;gap:6px;margin:0 0 8px}
.bar button{font:inherit;font-size:12px;padding:4px 10px;border:1px solid var(--border);border-radius:999px;
  background:transparent;color:var(--foreground);cursor:pointer}
.bar button[aria-pressed=true]{background:var(--foreground);color:var(--background);border-color:var(--foreground)}
.legend{display:flex;flex-wrap:wrap;gap:4px 14px;color:var(--dim);font-size:12px;margin:0 0 10px;min-height:18px}
.legend i{display:inline-block;width:10px;height:10px;border-radius:2px;margin-right:5px;vertical-align:-1px}
#grid{display:grid;grid-template-columns:repeat(16,1fr);gap:2px}
.cell{position:relative;aspect-ratio:1;border-radius:3px;cursor:pointer;outline:1px solid transparent;outline-offset:0}
.cell.sel{outline:2px solid var(--foreground);outline-offset:0;z-index:1}
.cell.blind{background:repeating-conic-gradient(#000 0 25%,#2a2a2a 0 50%) 0 0/4px 4px}
#map{display:grid;grid-template-columns:18px repeat(16,1fr);gap:2px}
.lab{color:var(--dim);font-size:10px;display:flex;align-items:center;justify-content:flex-end;padding-right:3px}
.lab.b{justify-content:center;align-items:flex-start;padding:3px 0 0}
.star{position:absolute;left:3px;top:2px;width:7px;height:7px;border-radius:50%}
.s0{background:#ff6a5e}.s1{background:#ffd23f}.s2{background:#f2f2f2}.s3{background:#6aa9ff}
.st{position:absolute;right:3px;top:0;font-size:9px;line-height:11px;color:#fff;opacity:.8}
.nb{position:absolute;inset:0;background:radial-gradient(circle at 62% 55%,rgba(196,128,255,.45),transparent 64%);border-radius:3px;pointer-events:none}
.ws{position:absolute;left:3px;bottom:3px;display:flex;gap:2px}
.w{width:7px;height:7px;border-radius:50%;display:inline-block}
.w.rock{width:4px;height:4px;background:#8a8a8a;opacity:.55;margin-top:3px}
.w.port{background:#ffd23f;box-shadow:0 0 0 1px #fff}
.w.wild{background:#c07fff}.w.edge{background:#ff4d4d}
.k0{background:#8dd35f}.k1{background:#c9a06a}.k2{background:#aab6c8}.k3{background:#f0e060}.k4{background:#e8e8e8}.k5{background:#f080d0}
.bc{position:absolute;left:50%;top:50%;width:10px;height:10px;margin:-5px 0 0 -5px;border:2px solid #fff;border-radius:50%;opacity:.9;pointer-events:none}
.bc.dark{border-color:#888;border-style:dashed}
.home{position:absolute;inset:-1px;border:2px solid #fff;border-radius:5px;pointer-events:none}
.detail{background:var(--card);border-radius:var(--radius);padding:16px;margin-top:14px;min-height:120px}
.detail h3{margin:0 0 6px;font-size:17px;font-weight:600}
.detail p{margin:6px 0 0}
.k{color:var(--dim)}
table{border-collapse:collapse;width:100%;font-size:12.5px}
th,td{text-align:left;padding:4px 8px 4px 0;border-bottom:1px solid var(--border);vertical-align:top}
th{color:var(--dim);font-weight:500}
td.n{white-space:nowrap}
@media print{.bar{display:none}.cell{outline:none}}
</style></head><body>
<div class="wrap">
__TITLE__
<p class="sub">Seed <b>$__SEED__</b>. <b>256</b> quadrants, <b>__MARKETS__</b> worlds with a market and <b>__ROCKS__</b> barren ones,
<b>24</b> written worlds at fixed codes, <b>6</b> relay beacons, a blind spot of four. Every seed deals the sea differently;
the written worlds, the beacons and the blind spot stay where they are.</p>
<div class="bar" id="bar"></div>
<div class="legend" id="legend"></div>
<div id="map"></div>
<div class="detail" id="detail"></div>
<h2>The written worlds</h2>
<table><tr><th>Code</th><th>Name</th><th>Tier</th><th>Kind</th><th>What only it has</th></tr>__WRITTEN__</table>
<h2>The spine, the search's waypoints</h2>
<table><tr><th>#</th><th>Waypoint</th><th>Where</th><th>Needs</th></tr>__SPINE__</table>
</div>
<script>
const Q=__DATA__;
const HOME=__HOME__;
const OVERLAYS={
 region:{label:"Region",legend:[["The Concord","#e0a030"],["The Drift","#4a6a8a"],["The blind spot","#000"]],
   color:q=>q.blind?"#000":q.region==="concord"?"#e0a030":"#4a6a8a"},
 danger:{label:"Danger",legend:[["0 calm","#2e7d4f"],["1","#a9a527"],["2","#e07020"],["3 wild","#e03434"]],
   color:q=>["#2e7d4f","#a9a527","#e07020","#e03434"][q.danger]},
 star:{label:"Star",legend:[["Red dwarf","#ff6a5e"],["Yellow","#ffd23f"],["White","#b8b8b8"],["Blue giant","#6aa9ff"]],
   color:q=>["#ff6a5e","#ffd23f","#b8b8b8","#6aa9ff"][q.star]},
 markets:{label:"Markets",legend:[["None","#20262c"],["1","#3f7a62"],["2","#63b58e"],["3","#a8f0cb"]],
   color:q=>["#20262c","#3f7a62","#63b58e","#a8f0cb"][q.markets]},
 trade:{label:"What it sells",legend:[["Farm","#8dd35f"],["Mine","#c9a06a"],["Yard","#aab6c8"],["Capital","#f0e060"],["Outpost","#e8e8e8"],["Free port","#f080d0"],["Nothing","#20262c"]],
   color:q=>{const w=q.worlds.find(w=>w.market);return w?["#8dd35f","#c9a06a","#aab6c8","#f0e060","#e8e8e8","#f080d0"][w.kindIndex]:"#20262c"}},
 known:{label:"Known at the start",legend:[["Charted: the Concord's","#3a7bd5"],["Uncharted: the Drift's","#1b1f24"]],
   color:q=>q.charted?"#3a7bd5":"#1b1f24"},
 news:{label:"News age from "+HOME,legend:[["0 days: here","#7fe9ff"],["8 days","#3f8fc0"],["15 days: far","#4a2a5e"]],
   color:q=>`hsl(${198-q.dist*13} 70% ${56-q.dist*2.6}%)`},
 reach:{label:"Jump range 4 from "+HOME,legend:[["In reach","#2e7d4f"],["Out of reach","#20262c"]],
   color:q=>q.dist===0?"#7fe9ff":q.dist<=4?"#2e7d4f":"#20262c"}
};
let overlay="region",sel=Q.findIndex(q=>q.home);
const esc=s=>String(s).replace(/&/g,"&amp;").replace(/</g,"&lt;");
function show(i){
  const q=Q[i];let h=`<h3>${q.code}${q.home?" · the ship starts here":""}</h3><div class="k">${q.stars} · ${q.blind?"the blind spot":q.region==="concord"?"the Concord":"the Drift"} · danger ${q.blind?"–":q.danger}${q.station?" · a station":""}${q.nebula?" · a nebula":""} · ${q.dist} quadrants from ${HOME}</div>`;
  if(!q.worlds.length)h+=`<p>${q.blind?"Nothing is generated here: the chart shows only static.":"No worlds."}</p>`;
  else{h+="<table><tr><th>World</th><th>Kind</th><th>Tech</th><th>Sells</th><th>Buys</th></tr>";
    for(const w of q.worlds)h+=`<tr><td class="n">${esc(w.name)}${w.tier!=="sea"?` <span class="k">${w.tier}${w.power?", "+w.power:""}</span>`:""}</td><td>${w.kind||"–"}</td><td>${w.kind?w.tech:"–"}</td><td>${w.sells.join(", ")||"–"}</td><td>${w.buys.join(", ")||"–"}</td></tr>`;
    h+="</table>";
    for(const w of q.worlds)if(w.note)h+=`<p class="k">${esc(w.name)}: ${esc(w.note)}.</p>`;}
  document.getElementById("detail").innerHTML=h;
}
function draw(){
  const g=document.getElementById("map");g.innerHTML="";
  const put=(cls,html)=>{const d=document.createElement("div");d.className=cls;if(html!==null)d.innerHTML=html;g.appendChild(d);return d;};
  Q.forEach((q,i)=>{
    if(i%16===0)put("lab",String(16-i/16));
    const d=put("cell"+(q.blind?" blind":"")+(i===sel?" sel":""),null);
    d.style.background=OVERLAYS[overlay].color(q);
    let h=`<span class="star s${q.star}"></span>`;
    if(q.station)h+=`<span class="st">S</span>`;
    if(q.nebula)h+=`<span class="nb"></span>`;
    h+=`<span class="ws">`;
    for(const w of q.worlds)h+=w.tier!=="sea"?`<span class="w ${w.tier}"></span>`:w.market?`<span class="w k${w.kindIndex}"></span>`:`<span class="w rock"></span>`;
    h+=`</span>`;
    if(q.beacon)h+=`<span class="bc${q.beacon==="lit"?"":" dark"}"></span>`;
    if(q.home)h+=`<span class="home"></span>`;
    d.innerHTML=h;d.onmouseenter=()=>show(i);d.onclick=()=>{sel=i;draw();};
  });
  put("lab","");
  for(const c of "ABCDEFGHIJKLMNOP")put("lab b",c);
  document.getElementById("legend").innerHTML=OVERLAYS[overlay].legend.map(l=>`<span><i style="background:${l[1]}"></i>${l[0]}</span>`).join("");
}
function bars(){
  const b=document.getElementById("bar");
  for(const k in OVERLAYS){const u=document.createElement("button");u.type="button";u.textContent=OVERLAYS[k].label;
    u.setAttribute("aria-pressed",k===overlay);u.onclick=()=>{overlay=k;bars();draw();};b.appendChild(u);}
}
bars();draw();show(sel);
</script></body></html>
"""

ROOT_OWN = """:root{--background:#12151a;--foreground:#e6e1d3;--dim:#9a958a;--border:#343a43;--card:#171b21;--radius:10px}"""
BODY_OWN = """body{margin:0;padding:20px;background:var(--background);color:var(--foreground);
font:14px/1.45 ui-sans-serif,system-ui,-apple-system,"Segoe UI",Roboto,sans-serif}"""
BODY_FRAME = """body{margin:0;color:var(--foreground);font:14px/1.45 var(--font-sans,ui-sans-serif,system-ui,sans-serif)}"""
TITLE_OWN = '<h1>Long Haul: the astronomy of the galaxy</h1>\n<p class="sub">Every quadrant of one seed, from the model. '
TITLE_OWN += 'Choose what the chart colours, and point at a quadrant.</p>'


def quadrant(seed, x, y, home):
    q = G.quadrant(seed, (x, y))
    worlds = []
    for w in q.worlds:
        sells = [M.GOODS[g] for g in sorted(M.SELLS.get(w.kind, set()))] if w.market else []
        buys = [M.GOODS[g] for g in sorted(M.BUYS.get(w.kind, set()))] if w.market else []
        worlds.append(dict(name=w.name, kind=G.KINDS[w.kind] if w.kind is not None else None, kindIndex=w.kind,
                           tech=w.tech, tier=w.tier, power=w.power, note=w.note, market=w.market,
                           sells=sells, buys=buys))
    return dict(code=G.code(x, y), star=q.star, stars=G.STARS[q.star], station=q.station, nebula=q.nebula,
                danger=q.danger, region=G.region((x, y)), blind=q.blind,
                charted=G.region((x, y)) == "concord" and not q.blind,
                dist=G.dist((x, y), home.pos), worlds=worlds, markets=sum(w.market for w in q.worlds),
                home=(x, y) == home.pos, beacon="")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--seed", type=lambda s: int(s, 0), default=rng.START)
    ap.add_argument("--out", default=os.path.join(ROOT, "docs", "atlas.html"))
    ap.add_argument("--inline", default=None, help="also write the page for a frame: no background of its own")
    ap.add_argument("--width", type=int, default=760)
    args = ap.parse_args()
    seed = args.seed & 0xFFFF or rng.START
    home = G.written_world(seed, GM.START)
    quads = [quadrant(seed, x, y, home) for y in range(G.H) for x in range(G.W)]
    for code, lit, _ in G.BEACONS:
        x, y = G.parse(code)
        quads[y * G.W + x]["beacon"] = "lit" if lit else "dark"
    markets = sum(q["markets"] for q in quads)
    rocks = sum(1 for q in quads for w in q["worlds"] if not w["market"] and w["tier"] == "sea")

    def fill(page):
        page = page.replace("__ROOT__", ROOT_OWN).replace("__BODY__", BODY_OWN)
        page = page.replace("__TITLE__", TITLE_OWN).replace("__WIDTH__", str(args.width))
        page = page.replace("__SEED__", f"${seed:04X}").replace("__HOME__", json.dumps(GM.START))
        page = page.replace("__MARKETS__", str(markets)).replace("__ROCKS__", str(rocks))
        page = page.replace("__DATA__", json.dumps(quads, separators=(",", ":")))
        page = page.replace("__WRITTEN__", "".join(
            f'<tr><td class="n">{c}</td><td class="n">{n}</td><td>{t}</td><td>'
            f'{G.KINDS[k] + " " + str(tech) if k is not None else "–"}</td><td>{note}</td></tr>'
            for c, n, t, k, tech, pw, note in G.WRITTEN))
        page = page.replace("__SPINE__", "".join(
            f'<tr><td>{i}</td><td class="n">{name}</td><td class="n">{G.code(*G.written_world(seed, name).pos)}</td>'
            f'<td>{", ".join(f"{v} {k}" for k, v in needs.items()) or "nothing"}</td></tr>'
            for i, (flag, name, how, needs, costs, xp) in enumerate(GM.SPINE, 1)))
        return page

    os.makedirs(os.path.dirname(os.path.abspath(args.out)), exist_ok=True)
    with open(args.out, "w") as f:
        f.write(fill(PAGE))
    print(f"{args.out}: seed ${seed:04X}, {markets} markets, {rocks} barren worlds")
    if args.inline:
        page = fill(PAGE).replace(ROOT_OWN, ":root{--dim:var(--muted-foreground,var(--muted))}") \
            .replace(BODY_OWN, BODY_FRAME).replace(TITLE_OWN, "") \
            .replace(".wrap{max-width:%dpx;margin:0 auto}" % args.width, ".wrap{max-width:100%}") \
            .replace(".detail{background:var(--card);", ".detail{background:var(--card);border:1px solid var(--border);")
        with open(args.inline, "w") as f:
            f.write(page)
        print(args.inline)


if __name__ == "__main__":
    main()
