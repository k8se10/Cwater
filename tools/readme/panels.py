#!/usr/bin/env python3
"""Draws every picture with a number in it on the README, and the banner on the author's profile.
.github/workflows/readme-live.yml runs it every hour, after it has built Cwater and run its checks.

No count, name, colour or date is typed in here. Where each comes from:
  fluids, how heavy, how thick   include/cwater/fluid.hpp (the same table the simulation runs on)
  their colours                  include/cwater/looks.hpp, by the same formula the shader uses (Kubelka and Munk); what glows: Planck
  drops at a time, smallest drop session.hpp kMost, glass.hpp kSmallest
  checks                         what "suite" and "looks" printed when they ran just before this
  lines of code                  the files in git, without the generated shaders.h
  commits, dates                 git history, without bots
  stars, release, description    GitHub

If a source is missing or says something else than expected, it stops: nothing is published then, and the last good pictures stay up.

Usage: GITHUB_TOKEN=... python tools/readme/panels.py --repo k8se10/Cwater --checks suite.txt looks.txt --out DIR
"""
import argparse, base64, datetime as dt, io, json, math, os, random, re, subprocess, urllib.request
from pathlib import Path
from xml.sax.saxutils import escape

from fontTools import subset
from fontTools.pens.boundsPen import BoundsPen
from fontTools.pens.svgPathPen import SVGPathPen
from fontTools.pens.transformPen import TransformPen
from fontTools.ttLib import TTFont

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent.parent
BG, LINE, DIM, MID, INK = "#0f1214", "#252b2f", "#4d5960", "#98a4aa", "#f1f3ee"
RED, AMBER, GREEN, BLUE, PINK, VIOLET, AQUA = "#ff4b3e", "#ffb52e", "#35d07f", "#4d9dff", "#ff6ac1", "#a78bfa", "#3ad6e0"
MONTHS = ["Jan", "Feb", "Mar", "Apr", "May", "June", "July", "Aug", "Sept", "Oct", "Nov", "Dec"]
FONT = {w: TTFont(HERE / "fonts" / f"IsothermSans-{n}.ttf") for w, n in ((800, "ExtraBold"), (500, "Medium"))}
STILL = "@media (prefers-reduced-motion:reduce){*{animation:none!important}}"
used = set()


def stop(why):
    raise SystemExit(f"{why}, keeping the last pictures")


# ------------------------------------------------------------------------------------------------ where it comes from
def read(path):
    return (ROOT / path).read_text(encoding="utf-8")


def rows(path, table):
    """The lines of a C++ table, as nested lists of numbers and strings."""
    body = re.search(rf"{table}\[\]\s*=\s*\{{(.*?)\}}\s*;", re.sub(r"/\*.*?\*/|//[^\n]*", "", read(path)), re.S)
    if not body:
        stop(f"{path} has no {table}")
    text = re.sub(r"(?<=[\d.])f\b", "", body[1])
    text = re.sub(r"(?<![\d])\.(\d)", r"0.\1", text)
    text = re.sub(r"(\d)\.(?!\d)", r"\1.0", text)
    return json.loads("[" + text.replace("{", "[").replace("}", "]").strip().rstrip(",") + "]")


def number(path, name):
    found = re.search(rf"\b{name}\s*=\s*([\d.]+)f?\b", read(path))
    return float(found[1]) if found else stop(f"{path} has no {name}")


def git(*args):
    return subprocess.run(["git", *args], cwd=ROOT, check=True, capture_output=True, text=True, encoding="utf-8").stdout


def layer(soak, scatter, deep, bed):  # looks.hpp, Layer()
    k, s = 2 * soak, .75 * scatter + 1e-3
    a = 1 + k / s
    b = math.sqrt(max(a * a - 1, 1e-8))
    x = min(b * s * deep, 30)
    d = a * math.sinh(x) + b * math.cosh(x)
    r, t = math.sinh(x) / d, b / d
    return .485 * r / (1 - .5 * r) + t * t * bed / (1 - .5 * r * min(1, bed))


def planck(celsius):
    """How bright it glows in red, green and blue, as a colour: 1 for the strongest."""
    each = [l ** -5 / math.expm1(.014388 / (l * (celsius + 273))) for l in (630e-9, 550e-9, 465e-9)]
    return [e / max(each) for e in each]


def rgb(light):
    return "#" + "".join(f"{round(255 * min(1, max(0, c)) ** (1 / 2.2)):02x}" for c in light)


class Fluid:
    def __init__(self, f, l):
        f = f + [20, 0, -1e4][max(0, len(f) - 13):] if len(f) < 16 else f
        self.name, self.density, self.thin, self.slow, self.bend, self.power, self.holds = f[:7]
        self.warm, self.sets = f[13], f[15]
        if not self.density:                                        # water's own, by its temperature (Kell; IAPWS R12-08)
            t = self.warm
            self.density, self.thin = 999.85 + .0532 * t - .00756 * t * t + 4.4e-5 * t ** 3, 1.0016e-3 * 10 ** ((1.37023 * (20 - t) - 8.36e-4 * (20 - t) ** 2) / (109 + t))
        self.soak, self.scatter, _, self.metal = l[0], l[1], l[2], l[3]
        self.metal = self.metal or [0, 0, 0]
        self.hot = self.warm > 525                                  # Draper: from here on it can be seen to glow

    def at(self, shear):
        """Pa s when its layers pass each other this fast (1/s): fluid.hpp, Thick::At()."""
        m = self.thin + (self.slow * (1 + (self.bend * shear) ** 2) ** ((self.power - 1) / 2) if self.slow else 0)
        return m + (self.holds * (1 - math.exp(-200 * shear)) / (shear + 1e-6) if self.holds else 0)

    def colour(self, deep, bed=.9):
        if self.hot:                                                # brighter than the daylight on it: its glow is what one sees
            return planck(self.warm)
        return self.metal if self.metal[0] else [layer(a, s, deep, bed) for a, s in zip(self.soak, self.scatter)]


def gather(args):
    fluids, looks = rows("include/cwater/fluid.hpp", "kFluids"), rows("include/cwater/looks.hpp", "kLooks")
    if len(fluids) < 2 or len(fluids) != len(looks):
        stop(f"{len(fluids)} fluids and {len(looks)} looks")
    passed, checks = 0, []
    for path in args.checks:
        said = path.read_text(encoding="utf-8", errors="replace")
        good, wrong = len(re.findall(r"^  ok  ", said, re.M)), len(re.findall(r"^  BAD ", said, re.M))
        if not good or not re.search(rf"^all good: {good} of {good}$|^{wrong} of {good + wrong} are WRONG$", said, re.M):
            stop(f"{path} did not run to its end")
        passed += good
        checks += [(ok == "ok ", what.strip()) for ok, what in re.findall(r"^  (ok |BAD) (.+?)\s+[-\d.e+naif]+ .*\(should be", said, re.M)]
    head = {"User-Agent": "cwater-readme", "Accept": "application/vnd.github+json"}
    if os.environ.get("GITHUB_TOKEN"):
        head["Authorization"] = f"Bearer {os.environ['GITHUB_TOKEN']}"

    def api(path):
        with urllib.request.urlopen(urllib.request.Request(f"https://api.github.com/repos/{args.repo}{path}", headers=head), timeout=30) as r:
            return json.load(r)
    repo, releases = api(""), [r for r in api("/releases?per_page=100") if not r["draft"]]
    made = [dt.datetime.fromisoformat(l.split("\t")[0]).date() for l in git("log", "--format=%aI%x09%an").splitlines() if "[bot]" not in l]
    lines = sum(len(read(p).splitlines()) for p in git("ls-files").splitlines()
                if re.search(r"\.(hpp|h|cpp|comp|py)$", p) and not p.endswith("shaders.h"))
    return {"fluids": [Fluid(f, l) for f, l in zip(fluids, looks)], "passed": passed, "checks": checks, "all": len(checks),
            "drops": int(number("include/cwater/session.hpp", "kMost")), "smallest": number("include/cwater/glass.hpp", "kSmallest") * 2000,
            "lines": lines, "commits": len(made), "last": max(made), "stars": repo["stargazers_count"],
            "about": repo["description"] or "", "latest": releases[0]["tag_name"] if releases else ""}


# ------------------------------------------------------------------------------------------------ drawing
def width(text, size, weight=500):
    f = FONT[weight]
    cmap, hmtx = f.getBestCmap(), f["hmtx"]
    return sum(hmtx[cmap.get(ord(c), ".notdef")][0] for c in text) * size / f["head"].unitsPerEm


def text(x, y, s, size, fill, weight=500, room=1120, extra=""):
    if width(s, size, weight) > room:
        size = size * room / width(s, size, weight)                 # smaller rather than cut off
    used.update(s)
    return f'<text x="{x:.1f}" y="{y:.1f}" fill="{fill}" font-size="{size:.1f}" font-weight="{weight}" {extra}>{escape(s)}</text>'


def wrap(s, size, room):
    out = [""]
    for word in s.split():
        if out[-1] and width(f"{out[-1]} {word}", size) > room:
            out.append(word)
        else:
            out[-1] = f"{out[-1]} {word}".strip()
    return out


def font_css():
    css = ""
    for weight, name in ((800, "ExtraBold"), (500, "Medium")):
        f = TTFont(HERE / "fonts" / f"IsothermSans-{name}.ttf", recalcTimestamp=False)
        o = subset.Options()
        o.layout_features = ["kern", "liga"]
        s = subset.Subsetter(o)
        s.populate(text="".join(sorted(used)) or " ")
        s.subset(f)
        f.flavor = "woff2"
        b = io.BytesIO()
        f.save(b)
        css += f"@font-face{{font-family:Iso;font-weight:{weight};src:url(data:font/woff2;base64,{base64.b64encode(b.getvalue()).decode()}) format('woff2')}}"
    return css + "text{font-family:Iso,system-ui,sans-serif}"


def svg(w, h, title, css, body, panel=True):
    back = f'<rect x="1" y="1" width="{w - 2}" height="{h - 2}" rx="14" fill="{BG}" stroke="{LINE}" stroke-width="2"/>' if panel else ""
    return (f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {w} {h}" width="{w}" height="{h}" role="img"><title>{escape(title)}</title>'
            f"<style>{font_css()}{css}{STILL}</style>{back}{body}</svg>")


def letters(word, x, y, size):
    """The word as outlines, and its box: something a fluid can be poured into."""
    f = FONT[800]
    glyphs, cmap, k, d = f.getGlyphSet(), f.getBestCmap(), size / f["head"].unitsPerEm, ""
    low, high, right = y, y, x
    for ch in word:
        g = glyphs[cmap[ord(ch)]]
        pen = SVGPathPen(glyphs, ntos=lambda v: f"{v:.1f}".rstrip("0").rstrip("."))
        g.draw(TransformPen(pen, (k, 0, 0, -k, x, y)))
        box = BoundsPen(glyphs)
        g.draw(box)
        if box.bounds:
            low, high, right = max(low, y - box.bounds[1] * k), min(high, y - box.bounds[3] * k), x + box.bounds[2] * k
        d += pen.getCommands()
        x += g.width * k
    return d, high, low, right


def wave(x0, x1, y, high, long, deep):
    """A surface that repeats every 'long': slid along by that much it goes on for ever."""
    d, x = f"M{x0:.0f} {y:.1f}", x0
    while x < x1 + long:
        d += f"c{long * .182:.1f} {-high:.1f} {long * .318:.1f} {-high:.1f} {long / 2:.1f} 0s{long * .318:.1f} {high:.1f} {long / 2:.1f} 0"
        x += long
    return d + f"V{deep:.0f}H{x0:.0f}z"


def lively(f):
    """0 for what hardly moves, 1 for what moves like water: by how thick it is when it flows lazily (10/s), over its weight."""
    nu = f.at(10) / f.density
    return min(1, max(0, 1 - math.log10(nu / 1e-6) / 4.6))


def lighter(light, by):
    return rgb([min(1, c + by * (1.05 - c)) for c in light])


def best(f):
    """How deep it has to be to show the most colour (m): a smear of blood, a metre of water."""
    if f.hot or f.metal[0]:
        return .01
    def strong(deep):
        c = [v ** (1 / 2.2) for v in f.colour(deep)]
        return (max(c) - min(c)) * min(1, max(c) * 1.4)
    return max((10 ** (-5 + k / 12) for k in range(67)), key=strong)


def body_of(f):
    """Its colour: where it shows the most at the top, and four times as deep below."""
    top, deep = f.colour(best(f)), f.colour(best(f) * 4)
    if f.hot or f.metal[0]:
        deep = [c * .8 for c in top]
    return rgb(deep), rgb(top)


def show(f):  # a colour for words, light enough to read on the dark panel
    c = f.colour(best(f))
    while .2126 * c[0] + .7152 * c[1] + .0722 * c[2] < .16:
        c = [min(1, v * 1.25 + .012) for v in c]
    return rgb(c)


def heavy(f):
    return f"{round(f.density, -1 if f.density >= 1000 else 0):,.0f} kg per m³"


def thick(f, water):
    n = f.at(10) / water.at(10)
    if n < 1.5:
        return "as thin as water"
    return f"{float(f'{n:.2g}'):,.0f}× as thick as water"


def poured(fluids, clip, x0, x1, top, low, each, show_name):
    """One fluid after another rises in a shape, moves as its thickness lets it, and drains away. Returns css, body."""
    turn = each * len(fluids)
    css, body, tall = "", "", low - top
    for i, f in enumerate(fluids):
        go = lively(f)
        rise = .35 + 1.15 * (1 - go)                                # thick ones take their time
        a, b, c = rise / turn * 100, (each - .45) / turn * 100, each / turn * 100
        css += f"@keyframes u{i}{{0%{{transform:translateY({tall + 30:.0f}px);visibility:visible}}{a:.2f}%,{b:.2f}%{{transform:none}}{c:.2f}%{{transform:translateY({tall + 30:.0f}px);visibility:visible}}{c + .01:.2f}%,100%{{transform:translateY({tall + 30:.0f}px);visibility:hidden}}}}"
        css += f".u{i}{{animation:u{i} {turn}s {i * each}s ease-in-out infinite backwards{';' if not i else ';visibility:hidden;'}}}"
        deep, light = body_of(f)
        long = 120 + 100 * (1 - go)
        level = top + tall * .2
        slide = 0.9 + 9 * (1 - go) ** 1.5
        css += f".w{i}{{animation:w{i} {slide:.1f}s linear infinite}}@keyframes w{i}{{to{{transform:translateX({-long:.0f}px)}}}}"
        high = 4 + 13 * go
        body += (f'<linearGradient id="g{i}" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="{light}"/><stop offset=".55" stop-color="{deep}"/></linearGradient>'
                 f'<g class="u{i}"><path class="w{i}" style="animation-direction:reverse;animation-duration:{slide * 1.7:.1f}s" d="{wave(x0 - long, x1, level - 7, high * .8, long, low + 60)}" fill="{light}" opacity=".55"/>'
                 f'<path class="w{i}" d="{wave(x0, x1, level, high, long, low + 60)}" fill="url(#g{i})" stroke="{lighter(f.colour(best(f)), .35)}" stroke-width="3"/></g>')
    return css, f'<g clip-path="url(#{clip})">{body}</g>'


def turning(items, each, name="r"):
    """Lines that take turns in one place."""
    turn = each * len(items)
    share = 100 / len(items)
    css = (f".{name}{{opacity:0;animation:{name} {turn}s infinite}}.{name}0{{opacity:1}}@keyframes {name}{{0%{{opacity:0;transform:translateY(10px)}}"
           f"{share * .1:.2f}%,{share * .9:.2f}%{{opacity:1;transform:none}}{share:.2f}%,100%{{opacity:0;transform:translateY(-10px)}}}}")
    return css if len(items) > 1 else "", [f'class="{name} {name}{i}" style="animation-delay:{i * each}s"' if len(items) > 1 else "" for i in range(len(items))]


def plural(n, word):
    return f"{n:,} {word}" + ("" if n == 1 else "s")


def nice(d):
    return f"{d.day} {MONTHS[d.month - 1]}"


def facts(data):
    out = [f"{len(data['fluids'])} fluids, each with its real properties", f"{data['passed']} of {data['all']} checks against reality hold",
           f"Up to {data['drops']:,} drops at a time", f"{plural(data['commits'], 'commit')}, the latest on {nice(data['last'])}"]
    if data["latest"]:
        out.insert(0, f"{data['latest']} is out")
    if data["stars"]:
        out.append(plural(data["stars"], "star"))
    return out


def hero(data, w, h, size):
    """The name as a vessel: every fluid of the table is poured into it in turn."""
    used.clear()
    fluids, each, water = data["fluids"], 3, data["fluids"][0]
    base = 52 + size * .72
    d, top, low, right = letters("Cwater", 36, base, size)
    css, fill = poured(fluids, "n", 30, right, top, low, each, True)
    b = [f'<clipPath id="n"><path d="{d}"/></clipPath><path d="{d}" fill="#171c1f" stroke="{DIM}" stroke-width="6" stroke-linejoin="round"/><path d="{d}" fill="#171c1f"/>{fill}',
         f'<rect x="40" y="0" width="120" height="6" fill="{AQUA}"/>']
    more, turns = turning(fluids, each, "q")
    css += more
    x = right + 50
    for f, at in zip(fluids, turns):                                # which one it is, what it weighs, how thick it is
        c = show(f)
        b.append(f"<g {at}>{text(x, top + 44, f.name.capitalize(), 46, c, 800, w - 40 - x)}{text(x, top + 84, heavy(f), 24, INK, 500, w - 40 - x)}"
                 f"{text(x, top + 116, thick(f, water), 24, INK, 500, w - 40 - x)}{text(x, top + 148, f'{f.warm:,.0f} °C', 24, MID, 500, w - 40 - x)}</g>")
    y = low + 52
    first, _, rest = data["about"].removeprefix("Cwater:").strip().partition(":")     # the repository's description, its first part large
    b.append(text(40, y, first[:1].upper() + first[1:], 32, INK, 500))
    for line in wrap(rest.strip()[:1].upper() + rest.strip()[1:], 23, w - 80)[:2]:
        y += 36
        b.append(text(40, y, line, 23, MID))
    say = facts(data)
    more, turns = turning(say, 3)
    css += more
    b += [text(40, h - 30, line, 24, AQUA, 500, 1120, at) for line, at in zip(say, turns)]
    return svg(w, h, f"Cwater: {data['about']}", css, "".join(b))


def numbers(data):
    used.clear()
    f = data["fluids"]
    tiles = [(f"{len(f)}", "fluids, one line each", BLUE), (f"{data['passed']}/{data['all']}", "checks against reality hold", GREEN),
             (f"{data['drops']:,}", "drops at a time", AQUA), (f"{data['smallest']:g} mm", "the smallest drop on the glass", AMBER),
             (f"{data['lines']:,}", "lines of code", VIOLET), (f"{data['commits']:,}", f"commit{'' if data['commits'] == 1 else 's'}, the latest {nice(data['last'])}", PINK)]
    body = ""
    for i, (value, label, colour) in enumerate(tiles):
        x, y, at = 8 + i % 3 * 400, 8 + i // 3 * 206, 0.0
        body += (f'<rect x="{x}" y="{y}" width="384" height="190" rx="10" fill="{colour}"/>'
                 f'<clipPath id="t{i}"><rect x="{x}" y="{y + 34}" width="384" height="76"/></clipPath><g clip-path="url(#t{i})">')
        for j, ch in enumerate(value):
            body += f'<g class="o" style="animation-delay:{i * .18 + j * .07:.2f}s">{text(x + 28 + at, y + 98, ch, 66, BG, 800)}</g>'
            at += width(ch, 66, 800)
        body += "</g>" + text(x + 28, y + 154, label, 23, BG, 500, 336)
    css = (".o{animation:o 10s cubic-bezier(.2,.9,.2,1) infinite both}@keyframes o{0%{transform:translateY(84px)}"
           "7%,95%{transform:none}100%{transform:translateY(-84px)}}")
    return svg(1200, 412, "Cwater in numbers", css, body, False)


def tiles(data):
    """Every fluid in its own tub: it falls in as a drop or a thread and the surface answers, as its thickness has it."""
    used.clear()
    f, water, w, h, many = data["fluids"], data["fluids"][0], 288, 236, 4
    css, b = "", []
    for i, q in enumerate(f):
        x, y, go = 8 + i % many * 299, 8 + i // many * (h + 12), lively(q)
        deep, light = body_of(q)
        top, edge, mid = y + 158, lighter(q.colour(best(q)), .35), x + w - 46
        every, long = 1.5 + 4.5 * (1 - go), 72
        b.append(f'<clipPath id="c{i}"><rect x="{x + 1}" y="{y + 1}" width="{w - 2}" height="{h - 2}" rx="11"/></clipPath>'
                 f'<linearGradient id="g{i}" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="{light}"/><stop offset=".7" stop-color="{deep}"/></linearGradient>'
                 f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="12" fill="{BG}" stroke="{LINE}" stroke-width="2"/><g clip-path="url(#c{i})">')
        late = -((i * 7) % 10) / 10 * every
        if go > .45:                                                # thin: single drops, and a ring where each goes in
            b.append(f'<path class="d" style="animation-duration:{every:.1f}s;animation-delay:{late:.1f}s;transform-origin:{mid}px {top}px" d="M{mid} {top - 22}c6 11 10 15 10 21a10 10 0 0 1-20 0c0-6 4-10 10-21z" fill="{edge}"/>'
                     f'<path class="h" style="animation-duration:{.7 + 4 * (1 - go):.1f}s" d="{wave(x, x + w, top, 2 + 5 * go, long, y + h)}" fill="url(#g{i})" stroke="{edge}" stroke-width="2"/>'
                     f'<ellipse class="e" style="animation-duration:{every:.1f}s;animation-delay:{late:.1f}s;transform-origin:{mid}px {top + 8}px" cx="{mid}" cy="{top + 8}" rx="30" ry="6" fill="none" stroke="{edge}" stroke-width="3"/>')
        else:                                                       # thick: a thread that heaps up where it lands
            b.append(f'<path d="M{mid - 5} {y}C{mid - 4} {y + 80} {mid - 2} {top - 50} {mid - 2} {top - 8}h4C{mid + 2} {top - 50} {mid + 4} {y + 80} {mid + 5} {y}z" fill="{light}" stroke="{edge}" stroke-width="1.5"/>'
                     f'<path class="b" style="animation-duration:{every:.1f}s;animation-delay:{late:.1f}s" d="M{mid} {y - 14}c5 9 7 12 7 17a7 7 0 0 1-14 0c0-5 2-8 7-17z" fill="{edge}"/>'
                     f'<path d="M{x} {top + 4}H{mid - 78}C{mid - 34} {top + 4} {mid - 30} {top - 16} {mid} {top - 16}S{mid + 34} {top + 4} {mid + 78} {top + 4}V{y + h}H{x}z" fill="url(#g{i})" stroke="{edge}" stroke-width="2"/>')
        b.append("</g>" + text(x + 20, y + 42, q.name.capitalize(), 27, INK, 800, w - 40))
        b.append(text(x + 20, y + 74, heavy(q), 18, MID, 500, 200) + text(x + 20, y + 99, thick(q, water), 18, MID, 500, 196))
        b.append(text(x + 20, y + 124, f"{q.warm:,.0f} °C" if q.warm >= 50 else f"holds still under {q.holds:g} Pa" if q.holds >= 1 else "", 18, MID, 500, 200) if q.warm >= 50 or q.holds >= 1 else "")
    css += (f".d{{animation:d 2s cubic-bezier(.5,0,1,.6) infinite}}@keyframes d{{0%{{transform:translateY(-190px)}}45%,100%{{transform:translateY(34px)}}}}"
            ".e{opacity:0;animation:e 2s ease-out infinite}@keyframes e{0%,42%{opacity:0;transform:scale(.1)}45%{opacity:.9}80%,100%{opacity:0;transform:scale(1.6)}}"
            ".h{animation:h 2s linear infinite}@keyframes h{to{transform:translateX(-72px)}}"
            ".b{animation:b 4s ease-in infinite}@keyframes b{0%{transform:none}70%,100%{transform:translateY(170px)}}")
    return svg(1200, 4 + math.ceil(len(f) / many) * (h + 12) + 4, f"{len(f)} fluids", css, "".join(b), False)


def colours(data):
    """What each looks like from a smear to a tubful, over a white tile."""
    used.clear()
    f, left, right, rowh, top = [q for q in data["fluids"] if not q.hot and not q.metal[0]], 240, 1160, 40, 128
    lo, hi = -5, 0                                                  # .01 mm to 1 m
    h, n, b = top + len(f) * rowh + 62, 34, []
    b.append(f'<rect x="40" y="0" width="120" height="6" fill="{AQUA}"/>' + text(40, 58, "From a smear to a tubful", 34, INK, 800)
             + text(40, 94, "Each on a white tile. What it swallows and scatters decides, not a tint.", 22, MID))
    for i, q in enumerate(f):
        y = top + i * rowh
        stops = "".join(f'<stop offset="{k / n:.3f}" stop-color="{rgb(q.colour(10 ** (lo + (hi - lo) * k / n)))}"/>' for k in range(n + 1))
        b.append(f'<linearGradient id="g{i}">{stops}</linearGradient>' + text(40, y + 26, q.name.capitalize(), 21, INK, 500, left - 56)
                 + f'<g class="s" style="animation-delay:{i * .09:.2f}s"><rect x="{left}" y="{y + 3}" width="{right - left}" height="{rowh - 6}" rx="4" fill="url(#g{i})"/></g>')
    for k, name in ((-5, "0.01 mm"), (-4, "0.1 mm"), (-3, "1 mm"), (-2, "1 cm"), (-1, "10 cm"), (0, "1 m")):
        x = left + (right - left) * (k - lo) / (hi - lo)
        b.append(f'<path d="M{x:.0f} {h - 58}v8" stroke="{DIM}" stroke-width="2"/>' + text(x, h - 26, name, 19, MID, 500, 200, f'text-anchor="{"start" if k == lo else "end" if k == hi else "middle"}"'))
    b.append(f'<path class="k" d="M{left} {top}V{h - 58}" stroke="{INK}" stroke-width="2"/>')
    css = (".s{animation:s 12s cubic-bezier(.3,.8,.3,1) infinite both}@keyframes s{0%{clip-path:inset(0 100% 0 0)}14%,100%{clip-path:inset(0 0 0 0)}}"
           f".k{{animation:k 12s ease-in-out infinite}}@keyframes k{{0%,20%{{transform:none;opacity:0}}24%{{opacity:.8}}88%{{transform:translateX({right - left}px);opacity:.8}}92%,100%{{transform:translateX({right - left}px);opacity:0}}}}")
    return svg(1200, h, "The colour of every fluid by how deep it is", css, "".join(b))


def checks(data):
    """The last run of the checks, one cell for each."""
    used.clear()
    all_ = data["checks"]
    many, cell = 30, 36
    lines = math.ceil(len(all_) / many)
    h = 128 + lines * cell + 76
    bad = [what for ok, what in all_ if not ok]
    b = [f'<rect x="40" y="0" width="120" height="6" fill="{RED if bad else GREEN}"/>' + text(40, 58, f"{data['passed']} of {data['all']} hold", 34, INK, 800)
         + text(40, 94, "Formulas, measurements, and no fluid lost. Built and run again before every drawing of this.", 22, MID)]
    for i, (ok, what) in enumerate(all_):
        x, y = 40 + i % many * 37.4, 124 + i // many * cell
        b.append(f'<rect class="c" style="animation-delay:{i * 5 / len(all_):.2f}s" x="{x:.1f}" y="{y}" width="32" height="30" rx="4" fill="{GREEN if ok else RED}"><title>{escape(what)}</title></rect>')
    said = (bad or [what for _, what in random.Random(data["last"].toordinal()).sample(all_, len(all_)) if len(what) > 34])[:8]
    css, turns = turning(said, 3.5)
    b += [text(40, h - 30, what[:1].upper() + what[1:], 22, RED if bad else GREEN, 500, 1120, at) for what, at in zip(said, turns)]
    css += ".c{animation:c 14s infinite both}@keyframes c{0%{opacity:.12;transform:translateY(5px)}3%,94%{opacity:1;transform:none}100%{opacity:.12}}"
    return svg(1200, h, f"{data['passed']} of {data['all']} checks hold", css, "".join(b))


ICONS = {  # 13 x 13; what is marked 1 or 2 moves
    "drop": ["......#......", "......#......", ".....###.....", "....#####....", "....#####....", "...#######...", "..####1####..", "..###1#####..", "..###1#####..", "..####1####..", "...#######...", "....#####....", "............."],
    "wave": [".............", "....111......", "...11111.....", "..111.111....", ".111...11....", "111.....1...1", "11.........11", "#############", "#############", "#############", "#############", "#############", "............."],
    "prism": ["......#......", ".....###.....", ".....#.#.....", "....##.##....", "....#...#..11", "...##...##11.", "##.#..#..#...", "..###.#.##222", "..#......#...", ".##......##..", ".#........#11", "#############", "............."],
    "eye": [".............", ".............", "....#####....", "..##.....##..", ".#...###...#.", "#...#####...#", "#...##1##...#", "#...#####...#", ".#...###...#.", "..##.....##..", "....#####..1.", "...........1.", "............."]}


def card(name, title, lines, foot, colour):
    used.clear()
    cell, b = 12, [f'<rect x="30" y="0" width="70" height="6" fill="{colour}"/>']
    for r, row in enumerate(ICONS[name]):
        for c, ch in enumerate(row):
            if ch != ".":
                b.append(f'<rect class="{"m" if ch == "1" else "z" if ch == "2" else "n"}" x="{590 - 30 - 13 * cell + c * cell}" y="{34 + r * cell}" width="{cell - 2}" height="{cell - 2}" rx="1.5" fill="{INK if ch == "1" else MID if ch == "2" else colour}"/>')
    b.append(text(30, 76, title, 36, INK, 800, 350))
    b += [text(30, 118 + i * 29, line, 21, MID, 500, 360) for i, line in enumerate(lines)]
    b.append(text(30, 222, foot, 21, colour, 500, 530))
    css = (f".m{{animation:m 2.4s ease-in-out infinite}}.z{{animation:m 2.4s .8s ease-in-out infinite}}@keyframes m{{0%,100%{{transform:none;opacity:1}}50%{{transform:translate({-cell if name == 'wave' else 0}px,{cell if name == 'eye' else 0}px);opacity:{'1' if name in ('wave', 'eye') else '.15'}}}}}")
    return svg(590, 250, title, css, "".join(b))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--repo", required=True)
    ap.add_argument("--checks", required=True, nargs="+", type=Path)
    ap.add_argument("--out", required=True, type=Path)
    args = ap.parse_args()
    data = gather(args)
    f = data["fluids"]
    thin, stiff = min(f, key=lambda q: q.at(10) / q.density), max(f, key=lambda q: q.at(10))
    clear, dark = (pick([q for q in f if not q.hot and not q.metal[0]], key=lambda q: sum(q.soak)) for pick in (min, max))
    drawn = {"hero": hero(data, 1200, 400, 210),
             "banner": hero(data, 1200, 350, 180),
             "numbers": numbers(data), "fluids": tiles(data), "colours": colours(data), "checks": checks(data),
             "card-fluids": card("drop", "Any fluid", ["Each is one line in a table", "of real properties."], f"{len(f)} so far, from {thin.name} to {stiff.name}", BLUE),
             "card-flow": card("wave", "Drops and rivers", ["They fall, join, tear, pool,", "flood and push back."], f"Up to {data['drops']:,} drops at a time", AQUA),
             "card-colour": card("prism", "Real colours", ["From the light it swallows", "and scatters, never a tint."], f"Clearest: {clear.name}. Darkest: {dark.name}", AMBER),
             "card-glass": card("eye", "On your glass", ["Drops run, swing and tear", "as you look and move."], f"Down to {data['smallest']:g} mm", PINK)}
    args.out.mkdir(parents=True, exist_ok=True)
    for name, picture in drawn.items():
        (args.out / f"{name}.svg").write_text(picture, encoding="utf-8", newline="\n")
        print(f"{name}.svg, {len(picture) // 1024} KB")
    print("; ".join(facts(data)))


if __name__ == "__main__":
    main()
