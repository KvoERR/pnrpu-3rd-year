#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Генератор диаграммы компонентов KostyaBank (drawio + SVG)."""

import html as H

COLORS = {
    'domain':   ('#D9EAD3', '#2E6B27'),
    'app':      ('#CFE2F3', '#1F4E79'),
    'in':       ('#EAD1DC', '#7A3E5C'),
    'out':      ('#FCE5CD', '#8A4B08'),
    'infra':    ('#EFEFEF', '#555555'),
    'port':     ('#FFFFFF', '#7F7F7F'),
}

COMPONENTS = [
    dict(id='console', kind='in', x=20, y=180, w=280,
         tag='component', name='Adapters.Inbound.Console',
         lines=['Program.Main', 'ConsoleAtm: меню, ввод', 'вывод результата']),

    dict(id='inports', kind='port', x=380, y=180, w=240,
         tag='интерфейсы', name='Входящие порты',
         lines=['IAuthenticateCardUseCase', 'IWithdrawCashUseCase', 'IPrintReceiptUseCase',
                'IManageMoneyStorageUseCase', 'IManageCardStorageUseCase'],
         caption='объявлены в Domain'),

    dict(id='app', kind='app', x=700, y=180, w=400,
         tag='component', name='Application',
         lines=['AuthenticateCardUseCase', 'WithdrawCashUseCase', 'PrintReceiptUseCase',
                'ManageMoneyStorageUseCase', 'ManageCardStorageUseCase',
                'GetBalanceUseCase', 'CardDto, CardMapper']),

    dict(id='outports', kind='port', x=1180, y=180, w=240,
         tag='интерфейсы', name='Исходящие порты',
         lines=['ICardRepository', 'ICardStorageRepository', 'IMoneyStorage',
                'IReceiptPrinter', 'ICurrencyProvider'],
         caption='объявлены в Domain'),

    dict(id='out', kind='out', x=1500, y=180, w=320,
         tag='component', name='Adapters.Outbound',
         lines=['CardStorage (xlsx)', 'MoneyStorage (xlsx)', 'ExcelCardRepository',
                'ExcelPrinter', 'ExcelHelper', 'CbrCurrencyClient (ЦБ РФ)']),

    dict(id='domain', kind='domain', x=560, y=430, w=760,
         tag='component', name='Domain',
         lines=['Card (сущность)', 'CardValidator, DefaultNominalProvider',
                'AuthResult, OperationResult', 'MoneyStorageState, NominalCount']),

    dict(id='infra', kind='infra', x=380, y=30, w=1100,
         tag='component', name='Infrastructure',
         lines=['CompositionRoot.Build', 'ServiceCollection: порты и адаптеры',
                'ResiliencePolicies: retry, CB, timeout, fallback']),
]

HEAD = 40
ROW = 18
PAD = 14

for c in COMPONENTS:
    c['h'] = HEAD + ROW * len(c['lines']) + (20 if c.get('caption') else 0) + PAD

# рёбра: (from, to, вид, подпись, x1,y1,x2,y2, lx,ly)
EDGES = [
    ('console', 'inports', 'dep', 'вызывает', 300, 250, 380, 250, 340, 242),
    ('app', 'inports', 'dep', 'реализует', 700, 320, 620, 320, 660, 312),
    ('app', 'outports', 'dep', 'требует', 1100, 250, 1180, 250, 1140, 242),
    ('out', 'outports', 'dep', 'реализует', 1500, 320, 1420, 320, 1460, 312),
    ('app', 'domain', 'dep', 'использует', 900, 366, 900, 430, 910, 404),
    ('out', 'domain', 'use', 'использует Card', 1520, 366, 1320, 500, 1400, 430),
    ('infra', 'console', 'di', '', 420, 116, 160, 180, 0, 0),
    ('infra', 'app', 'di', '', 900, 116, 900, 180, 0, 0),
    ('infra', 'out', 'di', '', 1440, 116, 1660, 180, 0, 0),
]


def esc(s):
    return H.escape(str(s), quote=True)


def esc_attr(s):
    return H.escape(str(s), quote=True)


def component_svg(c):
    fill, stroke = COLORS[c['kind']]
    dash = ' stroke-dasharray="6 4"' if c['kind'] in ('port', 'infra') else ''
    parts = [
        f'<rect x="{c["x"]}" y="{c["y"]}" width="{c["w"]}" height="{c["h"]}" rx="10" '
        f'fill="{fill}" stroke="{stroke}" stroke-width="1.6"{dash}/>',
        f'<text x="{c["x"] + c["w"]/2}" y="{c["y"] + 16}" text-anchor="middle" font-size="10" '
        f'font-style="italic" fill="#666666">«{esc(c["tag"])}»</text>',
        f'<text x="{c["x"] + c["w"]/2}" y="{c["y"] + HEAD - 6}" text-anchor="middle" font-size="14" '
        f'font-weight="bold" fill="#111111">{esc(c["name"])}</text>',
        f'<line x1="{c["x"]}" y1="{c["y"] + HEAD}" x2="{c["x"] + c["w"]}" y2="{c["y"] + HEAD}" '
        f'stroke="{stroke}" stroke-width="1"/>',
    ]
    y = c['y'] + HEAD + 16
    for line in c['lines']:
        parts.append(f'<text x="{c["x"] + 12}" y="{y}" font-size="12" fill="#111111">{esc(line)}</text>')
        y += ROW
    if c.get('caption'):
        parts.append(f'<text x="{c["x"] + c["w"]/2}" y="{c["y"] + c["h"] - 10}" text-anchor="middle" '
                     f'font-size="10" font-style="italic" fill="#666666">{esc(c["caption"])}</text>')
    return parts


def build_svg():
    w = max(c['x'] + c['w'] for c in COMPONENTS) + 40
    h = max(c['y'] + c['h'] for c in COMPONENTS) + 40
    out = [
        f'<svg xmlns="http://www.w3.org/2000/svg" width="{w}" height="{h}" viewBox="0 0 {w} {h}" '
        f'font-family="Segoe UI, Arial, sans-serif">',
        f'<rect width="{w}" height="{h}" fill="#ffffff"/>',
        '<defs>'
        '<marker id="m-open" viewBox="0 0 14 14" refX="13" refY="7" markerWidth="14" markerHeight="14" orient="auto">'
        '<path d="M1 1 L13 7 L1 13" fill="none" stroke="#444444" stroke-width="1.4"/></marker>'
        '<marker id="m-open-grey" viewBox="0 0 14 14" refX="13" refY="7" markerWidth="14" markerHeight="14" orient="auto">'
        '<path d="M1 1 L13 7 L1 13" fill="none" stroke="#777777" stroke-width="1.3"/></marker>'
        '</defs>',
    ]

    for c in COMPONENTS:
        out.extend(component_svg(c))

    for (frm, to, kind, label, x1, y1, x2, y2, lx, ly) in EDGES:
        if kind == 'di':
            out.append(f'<line x1="{x1}" y1="{y1}" x2="{x2}" y2="{y2}" stroke="#777777" '
                       f'stroke-width="1.2" stroke-dasharray="5 4" marker-end="url(#m-open-grey)"/>')
            continue

        dash = ' stroke-dasharray="5 3"' if kind == 'use' else ''
        color = '#666666' if kind == 'use' else '#444444'
        out.append(f'<line x1="{x1}" y1="{y1}" x2="{x2}" y2="{y2}" stroke="{color}" '
                   f'stroke-width="1.3"{dash} marker-end="url(#m-open)"/>')
        if label:
            out.append(f'<text x="{lx}" y="{ly}" text-anchor="middle" font-size="11" fill="#333333" '
                       f'stroke="#ffffff" stroke-width="3" paint-order="stroke">{esc(label)}</text>')

    out.append(f'<text x="20" y="{h - 12}" font-size="11" fill="#666666">'
               f'сплошная стрелка — зависимость (вызывает / реализует / использует); '
               f'пунктир — сборка в Composition Root</text>')
    out.append('</svg>')
    return '\n'.join(out)


def build_drawio():
    def style(c):
        fill, stroke = COLORS[c['kind']]
        dash = 'dashed=1;' if c['kind'] in ('port', 'infra') else ''
        return (f'rounded=1;whiteSpace=wrap;html=1;fillColor={fill};strokeColor={stroke};'
                f'strokeWidth=2;{dash}align=center;verticalAlign=top;spacingTop=6;fontSize=13;')

    def value(c):
        raw = (f'<i>«{c["tag"]}»</i><br><b>{c["name"]}</b><br>'
               + '<br>'.join(c['lines']))
        if c.get('caption'):
            raw += f'<br><i>{c["caption"]}</i>'
        return esc_attr(raw)

    cells = []
    for i, c in enumerate(COMPONENTS, 1):
        c['cell'] = f'comp_{i}'
        cells.append(
            f'<mxCell id="{c["cell"]}" value="{value(c)}" style="{style(c)}" vertex="1" parent="1">'
            f'<mxGeometry x="{c["x"]}" y="{c["y"]}" width="{c["w"]}" height="{c["h"]}" as="geometry"/></mxCell>')

    by_id = {c['id']: c for c in COMPONENTS}
    for n, (frm, to, kind, label, *_rest) in enumerate(EDGES, 1):
        if kind == 'di':
            st = 'endArrow=open;endFill=0;dashed=1;html=1;strokeColor=#777777;'
        elif kind == 'use':
            st = 'endArrow=open;endFill=0;dashed=1;html=1;strokeColor=#666666;'
        else:
            st = 'endArrow=open;endFill=0;html=1;strokeColor=#444444;'
        cells.append(
            f'<mxCell id="edge_{n}" value="{esc_attr(label)}" style="{st}" edge="1" parent="1" '
            f'source="{by_id[frm]["cell"]}" target="{by_id[to]["cell"]}">'
            f'<mxGeometry relative="1" as="geometry"/></mxCell>')

    body = '\n        '.join(cells)
    return ('<mxfile host="app.diagrams.net" agent="MultiTool" version="24.7.17" type="device">'
            '<diagram id="kostyabank-components" name="KostyaBank — Component Diagram">'
            '<mxGraphModel dx="1200" dy="700" grid="1" gridSize="10" guides="1" tooltips="1" '
            'connect="1" arrows="1" fold="1" page="1" pageScale="1" pageWidth="1860" pageHeight="700" '
            'math="0" shadow="0"><root><mxCell id="0"/><mxCell id="1" parent="0"/>'
            f'{body}</root></mxGraphModel></diagram></mxfile>')


with open('component-diagram.svg', 'w', encoding='utf-8') as f:
    f.write(build_svg())
with open('component-diagram.drawio', 'w', encoding='utf-8') as f:
    f.write(build_drawio())
print('component diagram OK; components:', len(COMPONENTS))
