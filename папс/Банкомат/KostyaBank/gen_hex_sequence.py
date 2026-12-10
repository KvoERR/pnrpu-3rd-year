#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Генератор диаграммы гексагона и sequence-диаграммы (SVG)."""

import html as H

def esc(s):
    return H.escape(str(s), quote=True)


def defs(colors=("#444444", "#666666")):
    return (
        '<defs>'
        '<marker id="m-open" viewBox="0 0 14 14" refX="13" refY="7" markerWidth="14" markerHeight="14" orient="auto">'
        '<path d="M1 1 L13 7 L1 13" fill="none" stroke="#444444" stroke-width="1.4"/></marker>'
        '<marker id="m-grey" viewBox="0 0 14 14" refX="13" refY="7" markerWidth="14" markerHeight="14" orient="auto">'
        '<path d="M1 1 L13 7 L1 13" fill="none" stroke="#777777" stroke-width="1.3"/></marker>'
        '<marker id="m-blue" viewBox="0 0 14 14" refX="13" refY="7" markerWidth="14" markerHeight="14" orient="auto">'
        '<path d="M1 1 L13 7 L1 13" fill="none" stroke="#1F4E79" stroke-width="1.4"/></marker>'
        '</defs>'
    )


def box(x, y, w, h, fill, stroke, title, tag=None, dashed=False, rx=10):
    dash = ' stroke-dasharray="6 4"' if dashed else ''
    out = [f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{rx}" fill="{fill}" stroke="{stroke}" stroke-width="1.6"{dash}/>']
    ty = y + 20
    if tag:
        out.append(f'<text x="{x + w/2}" y="{ty}" text-anchor="middle" font-size="10" font-style="italic" fill="#666">{esc(tag)}</text>')
        ty += 10
    out.append(f'<text x="{x + w/2}" y="{ty + 6}" text-anchor="middle" font-size="13" font-weight="bold" fill="#111">{esc(title)}</text>')
    return out


def build_hexagon():
    W, H = 1240, 800
    out = [f'<svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="{H}" viewBox="0 0 {W} {H}" '
           'font-family="Segoe UI, Arial, sans-serif">',
           f'<rect width="{W}" height="{H}" fill="#ffffff"/>', defs()]

    # hexagon
    pts = "620,150 810,260 810,480 620,590 430,480 430,260"
    out.append(f'<polygon points="{pts}" fill="#D9EAD3" stroke="#2E6B27" stroke-width="2.4"/>')
    out.append('<text x="620" y="300" text-anchor="middle" font-size="16" font-weight="bold" fill="#1d4d17">Ядро (hexagon)</text>')
    out.append('<text x="620" y="322" text-anchor="middle" font-size="12" fill="#1d4d17">Domain + Application</text>')
    core = ['Card (сущность)', 'CardValidator, DefaultNominalProvider',
            'AuthResult, OperationResult, BalanceInfo', '5 use cases, DTO, CardMapper']
    yy = 352
    for line in core:
        out.append(f'<text x="620" y="{yy}" text-anchor="middle" font-size="11" fill="#111">{esc(line)}</text>')
        yy += 18

    # inbound ports (left)
    out += box(300, 235, 150, 280, '#F3F8FE', '#1F4E79', 'Входящие порты', tag='объявлены в Domain', dashed=True)
    in_ports = ['IAuthenticateCard', 'IWithdrawCash', 'IPrintReceipt', 'IGetBalance',
                'IManageMoneyStorage', 'IManageCardStorage']
    yy = 290
    for p in in_ports:
        out.append(f'<text x="375" y="{yy}" text-anchor="middle" font-size="10" fill="#111">{esc(p)}</text>')
        yy += 34

    # outbound ports (right)
    out += box(790, 235, 150, 280, '#F3F8FE', '#1F4E79', 'Исходящие порты', tag='объявлены в Domain', dashed=True)
    out_ports = ['ICardRepository', 'ICardStorageRepository', 'IMoneyStorage',
                 'IReceiptPrinter', 'ICurrencyProvider']
    yy = 290
    for p in out_ports:
        out.append(f'<text x="865" y="{yy}" text-anchor="middle" font-size="10" fill="#111">{esc(p)}</text>')
        yy += 38

    # adapters
    out += box(30, 300, 220, 150, '#EAD1DC', '#7A3E5C', 'Adapters.Inbound', tag='component')
    out.append('<text x="140" y="372" text-anchor="middle" font-size="11" fill="#111">ConsoleAtm</text>')
    out.append('<text x="140" y="392" text-anchor="middle" font-size="11" fill="#111">Program.Main</text>')

    out += box(990, 300, 220, 150, '#FCE5CD', '#8A4B08', 'Adapters.Outbound', tag='component')
    for i, t in enumerate(['CardStorage, MoneyStorage', 'ExcelCardRepository, ExcelPrinter', 'CbrCurrencyClient']):
        out.append(f'<text x="1100" y="{372 + i*20}" text-anchor="middle" font-size="10" fill="#111">{esc(t)}</text>')

    # infrastructure
    out += box(470, 690, 340, 76, '#EFEFEF', '#555555', 'Infrastructure', tag='component', dashed=True)
    out.append('<text x="640" y="740" text-anchor="middle" font-size="10" fill="#111">Composition Root, DI, Polly</text>')

    # edges
    out.append('<line x1="250" y1="375" x2="300" y2="375" stroke="#444" stroke-width="1.4" marker-end="url(#m-open)"/>')
    out.append('<text x="275" y="365" text-anchor="middle" font-size="10" fill="#333">вызывает</text>')

    out.append('<line x1="450" y1="375" x2="430" y2="375" stroke="#1F4E79" stroke-width="1.4" marker-end="url(#m-blue)"/>')

    out.append('<line x1="810" y1="375" x2="790" y2="375" stroke="#1F4E79" stroke-width="1.4" marker-end="url(#m-blue)"/>')

    out.append('<line x1="940" y1="375" x2="990" y2="375" stroke="#444" stroke-width="1.4" marker-end="url(#m-open)"/>')
    out.append('<text x="965" y="365" text-anchor="middle" font-size="10" fill="#333">реализует</text>')

    # infra dashed
    out.append('<line x1="470" y1="700" x2="140" y2="450" stroke="#777" stroke-width="1.2" stroke-dasharray="5 4" marker-end="url(#m-grey)"/>')
    out.append('<line x1="640" y1="690" x2="640" y2="590" stroke="#777" stroke-width="1.2" stroke-dasharray="5 4" marker-end="url(#m-grey)"/>')
    out.append('<line x1="810" y1="700" x2="1100" y2="450" stroke="#777" stroke-width="1.2" stroke-dasharray="5 4" marker-end="url(#m-grey)"/>')

    out.append(f'<text x="20" y="{H - 16}" font-size="11" fill="#666">'
               'ядро не знает об адаптерах; зависимости направлены внутрь; пунктир — сборка в Composition Root</text>')
    out.append('</svg>')
    return '\n'.join(out)


def build_sequence():
    W, H = 1320, 860
    out = [f'<svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="{H}" viewBox="0 0 {W} {H}" '
           'font-family="Segoe UI, Arial, sans-serif">',
           f'<rect width="{W}" height="{H}" fill="#ffffff"/>', defs()]

    xs = [70, 250, 470, 650, 860, 1040, 1210]
    names = ['ConsoleAtm\n(адаптер)', 'IGetBalance\nUseCase', 'GetBalance\nUseCase', 'ICardSession',
             'ICurrency\nProvider', 'Resilience\n(Polly)', 'CbrCurrency\nClient']
    widths = [150, 130, 130, 120, 110, 110, 120]

    top = 30
    bottom = 760
    for x, n, w in zip(xs, names, widths):
        out.append(f'<rect x="{x - w/2}" y="{top}" width="{w}" height="54" rx="8" fill="#CFE2F3" stroke="#1F4E79"/>')
        for i, part in enumerate(n.split('\n')):
            out.append(f'<text x="{x}" y="{top + 22 + i*16}" text-anchor="middle" font-size="11" font-weight="bold" fill="#111">{esc(part)}</text>')
        out.append(f'<line x1="{x}" y1="{top + 54}" x2="{x}" y2="{bottom}" stroke="#9aa7b4" stroke-width="1" stroke-dasharray="5 5"/>')

    def msg(y, x1, x2, label, arrow=True, dashed=False):
        dash = ' stroke-dasharray="5 4"' if dashed else ''
        marker = ' marker-end="url(#m-open)"' if arrow else ''
        out.append(f'<line x1="{x1}" y1="{y}" x2="{x2}" y2="{y}" stroke="#333" stroke-width="1.3"{dash}{marker}/>')
        out.append(f'<text x="{(x1 + x2) / 2}" y="{y - 8}" text-anchor="middle" font-size="10" fill="#222" '
                   f'stroke="#ffffff" stroke-width="3" paint-order="stroke">{esc(label)}</text>')

    y = 130
    msg(y, xs[0], xs[1], 'GetBalanceAsync()'); y += 55
    msg(y, xs[1], xs[2], 'ExecuteAsync()'); y += 55
    msg(y, xs[2], xs[3], 'Current'); y += 45
    msg(y, xs[3], xs[2], 'Card', dashed=True); y += 55
    msg(y, xs[2], xs[4], 'GetRateAsync(RUB, USD)'); y += 55
    msg(y, xs[4], xs[5], 'execute(pipeline)'); y += 55
    msg(y, xs[5], xs[6], 'GET XML_daily.asp'); y += 55

    # alt fragment
    frag_top = y - 25
    frag_h = 150
    out.append(f'<rect x="180" y="{frag_top}" width="1130" height="{frag_h}" fill="none" stroke="#777" stroke-width="1"/>')
    out.append(f'<rect x="180" y="{frag_top}" width="120" height="22" fill="#EFEFEF" stroke="#777"/>')
    out.append(f'<text x="240" y="{frag_top + 15}" text-anchor="middle" font-size="10" fill="#333">alt</text>')

    msg(y, xs[5], xs[6], 'HTTP 200 / 4xx / 5xx / timeout'); y += 45
    msg(y, xs[6], xs[5], 'DTO или исключение', dashed=True); y += 45
    msg(y, xs[5], xs[4], 'rate или null (fallback)', dashed=True); y += 45

    out.append(f'<text x="200" y="{frag_top + frag_h - 10}" font-size="10" fill="#555">'
               'Retry (2) только для 5xx/timeout; Circuit Breaker после 3 отказов; Timeout 5 с</text>')

    y += 15
    msg(y, xs[4], xs[2], 'decimal? rate'); y += 45
    msg(y, xs[2], xs[1], 'BalanceInfo(Rub, Usd, Rate)', dashed=True); y += 45
    msg(y, xs[1], xs[0], 'BalanceInfo', dashed=True); y += 50
    out.append(f'<text x="{xs[0] + 20}" y="{y}" font-size="10" fill="#222">'
               'вывод: «Баланс: 1 052 ₽» и «В долларах: $12.71»</text>')

    out.append(f'<text x="20" y="{H - 16}" font-size="11" fill="#666">'
               'ключевой сценарий: баланс в долларах через внешний API с ACL и политиками устойчивости</text>')
    out.append('</svg>')
    return '\n'.join(out)


with open('hexagon-diagram.svg', 'w', encoding='utf-8') as f:
    f.write(build_hexagon())
with open('sequence-balance.svg', 'w', encoding='utf-8') as f:
    f.write(build_sequence())
print('hexagon + sequence OK')
