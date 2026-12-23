"""Generate a local, self-contained interactive briefing from the release CSV files.
Run python3 -B tools/survival_dashboard.py docs/lab output.html
"""
import json
import csv
import sys
import math
from pathlib import Path
from survival_report import (Curve, TARGETS, STANDARD, read_rows, median_interval,
                             survival_bounds, phase_stats, pct, num)

root = Path(sys.argv[1])
cycle = sum(STANDARD)
def read(stem):
    with (root / (stem+'.csv')).open() as f:
        return list(read_rows(f))

def days(t):
    return num(t/cycle) if t is not None and math.isfinite(t) else '—'

def table(headings, rows):
    def line(row, tag):
        return '<tr>'+''.join(f'<{tag}>{cell}</{tag}>' for cell in row)+'</tr>'
    return ('<div class="wrap"><table><thead>'+line(headings, 'th')+'</thead><tbody>'+
            ''.join(line(row, 'td') for row in rows)+'</tbody></table></div>')

curves = []
summary = []
risk = []
classes = {}
for tier, (lo, hi) in TARGETS.items():
    cohort = read(tier.lower())
    assert len(cohort) == 99 and all(r['schedule']==STANDARD and r['difficulty']==tier for r in cohort)
    assert len({r['seed'] for r in cohort}) == len(cohort)
    assert len({r['limit_s'] for r in cohort}) == 1
    km = Curve(cohort)
    l, h = median_interval(cohort)
    left, right = survival_bounds(cohort,cycle)
    cap = int(cohort[0]['limit_s'])
    summary.append([tier, f'{lo}–{hi}', '<strong>'+days(km.median)+'</strong>', f'{days(l)}–{days(h)}' if math.isfinite(h) else f'{days(l)} to unbounded',
                    pct(km.at(cycle)), f'{pct(left)}–{pct(right)}', pct(1-km.at(180)),
                    f'{sum(1 for r in cohort if not r["died"])} / 99'])
    minutes, rates = phase_stats(cohort)
    risk.append([tier, *map(num,rates), num(rates[2]/rates[0])+'×',
                 num(sum(r['healing'] for r in cohort)/sum(minutes)),
                 num(sum(r['kills'] for r in cohort)/sum(minutes))])
    curves.append(dict(label=tier, cap=cap, x=km.times, y=km.survival))
    for name in sorted({r['class'] for r in cohort}):
        subset = [r for r in cohort if r['class']==name]
        classes.setdefault(name,[name,len(subset)]).append(days(Curve(subset).rmst(3*cycle)))
    if tier=='Medium':
        reference = cohort[:33]

with (root/'medium-control.csv').open() as f:
    original = list(csv.DictReader(f))
paired=read('medium-paired')
assert [(int(r['seed']),r['hero']) for r in original] == [(int(r['seed']),r['hero']) for r in paired]
assert all(float(r['seconds'])==1800 and not int(r['died']) for r in original)
matched = []
for name, group in [('Beginner', read('beginner')), ('Ordinary', reference),
                    ('Experienced', read('experienced')),('Expert',read('expert')),
                    ('Exploit', read('exploit')),('Ordinary · traits off', read('traits-off'))]:
    assert [(r['seed'],r['hero']) for r in group] == [(r['seed'],r['hero']) for r in reference]
    curve = Curve(group)
    matched.append([name, days(curve.median),days(curve.rmst(4*cycle)),pct(curve.at(cycle)),
                    sum(1 for r in group if not r['died'])])
custom = read('short-cycle')
cc = sum(custom[0]['schedule'])
assert cc==180
doc = (Path(__file__).with_name("survival_dashboard.html.in")).read_text()
# Embedded preview for readers that disable local JavaScript.
def still_chart(curves):
    def x(s):
        return round(53+929*s/1800, 2)
    def y(p):
        return round(255-234*p, 2)
    svg = ['<svg viewBox="0 0 998 288" role="img" aria-label="Survival over the first 30 minutes">']
    for t in (480,1080,1680):
        svg.append(f'<rect x="{x(t)}" y="21" width="61.93" height="234" fill="#21354b"/>')
    for n in range(0,101,25):
        row = y(n/100)
        svg.append(f'<path d="M53 {row}h929" stroke="#3f5667"/><text x="44" y="{row+4}" text-anchor="end" fill="#bfd0dc" font-size="13">{n}%</text>')
    for n in range(0,31,5):
        svg.append(f'<text x="{x(n*60)}" y="281" text-anchor="middle" fill="#bfd0dc" font-size="12">{n}m</text>')
    legend = []
    for c, color in zip(curves, ("#4ce6d1","#ffc766","#ff857b")):
        d='M53 21'
        dawn = 1
        for t,p in zip(c['x'],c['y']):
            if t<=600:
                dawn=p
            if t<=1800:
                d+=f'H{x(t)}V{y(p)}'
        svg.append(f'<path d="{d}H982" fill="none" stroke="{color}" stroke-width="2.4"/>')
        legend.append(f'<span style="color:{color}">{c["label"]} {pct(dawn)}</span>')
    return ''.join(svg)+'</svg><div class="marks"><b>First dawn</b>'+''.join(legend)+'</div>'

fields = {
'static': still_chart(curves),
'series':json.dumps(curves, separators=(',',':')),
'newcount':str(sum(1 for r in paired if not r['died'])),
'newmedian':f'{Curve(paired).median/60:.1f}',
'customdawn':pct(Curve(custom).at(cc)),
'summary':table(['Difficulty','Target days','Median days','95% bounds','First dawn','95% bounds','Dead by 3 min','Capped'], summary),
'pressure':table(['Difficulty','Day','Afternoon','Night','Night / day','Healing / min','Kills / min'],risk),
'classes':table(['Class','Runs per tier','Easy','Medium','Hard'],classes.values()),
'profiles':table(['Bot policy','Median days','Mean through day 4','First dawn','Capped / 33'],matched),
}
for name, value in fields.items():
    doc=doc.replace('@@'+name+'@@', value)
assert '@@' not in doc
Path(sys.argv[2]).write_text(doc)
