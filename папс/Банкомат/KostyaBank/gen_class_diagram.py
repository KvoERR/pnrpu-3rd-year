#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Генератор диаграммы классов KostyaBank по слоям (drawio + SVG-превью)."""

import html as H

def esc(s):
    return H.escape(str(s), quote=True)

def esc_attr(s):
    return H.escape(str(s), quote=True).replace('\n', '&#10;')

# ---------------------------------------------------------------------------
# Модель: (слой, имя, тип, поля, методы, bases)
# тип: ci=класс, in=интерфейс, ab=абстрактный, st=статический
# ---------------------------------------------------------------------------
CLASSES = [
    ("Domain", "Card", "ci",
        ["+ CardNumber: String", "+ HolderName: String", "+ Balance: decimal", "+ PinCode: String"],
        [], []),

    ("Application", "ICardAuthService", "in",
        ["+ Authenticate(cardNumber, pinCode): AuthResult", "+ IsCardBlocked(cardNumber): bool"], [], []),
    ("Application", "ICardValidator", "in",
        ["+ ValidateCardNumber(cardNumber): ValidationResult", "+ ValidatePin(pinCode): ValidationResult"], [], []),
    ("Application", "ICardRepository", "in",
        ["+ GetCardByNumber(cardNumber): Card?"], [], []),
    ("Application", "ICardStorageReader", "in",
        ["+ Count: int", "+ Cards: IEnumerable&lt;Card&gt;", "+ GetCardByNumber(cardNumber): Card?"], [], []),
    ("Application", "ICardStorageWriter", "in",
        ["+ AddCard(card): bool", "+ RemoveCard(cardNumber): bool", "+ Clear(): void"], [], []),
    ("Application", "ICardStorageRepository", "in",
        [], [], ["ICardStorageReader", "ICardStorageWriter"]),
    ("Application", "IMoneyStorageData", "in",
        ["+ Sum: int", "+ Add(nominal, count): void", "+ GetCount(nominal): int",
         "+ Remove(nominal, count): bool", "+ Clear(): void", "+ GetAll(): IEnumerable"], [], []),
    ("Application", "IMoneyStorageReader", "in",
        ["+ SumMoney(): int", "+ GetCountByNominal(nominal): int"], [], []),
    ("Application", "IMoneyStorageWriter", "in",
        ["+ TakeMoney(amount): void", "+ AddMoney(nominal, count): void",
         "+ RemoveMoney(nominal, count): bool", "+ ClearStorage(): int"], [], []),
    ("Application", "IMoneyStorageReloader", "in",
        ["+ Reload(): void"], [], []),
    ("Application", "IMoneyStorageRepository", "in",
        [], [], ["IMoneyStorageReader", "IMoneyStorageWriter", "IMoneyStorageReloader"]),
    ("Application", "INominalProvider", "in",
        ["+ Nominals: ReadOnlyCollection&lt;int&gt;"], [], []),
    ("Application", "IReceiptPrinter", "in",
        ["+ SaveWithdrawDoc(amount, card, date): String", "+ SaveBalanceDoc(card, date): String"], [], []),
    ("Application", "INavigator", "in",
        ["+ CurrentView: object?", "+ Navigate&lt;TViewModel&gt;(args): void"], [], []),
    ("Application", "IViewModelFactory", "in",
        ["+ Create&lt;T&gt;(args): T"], [], []),

    ("Application", "ValidationResult", "ci",
        ["+ IsValid: bool", "+ ErrorMessage: String?"],
        ["+ Ok(): ValidationResult", "+ Fail(error): ValidationResult"], []),
    ("Application", "AuthResult", "ci",
        ["+ Success: bool", "+ Card: Card?", "+ ErrorMessage: String?",
         "+ StatusText: String?", "+ CardWasBlocked: bool"],
        ["+ Ok(card): AuthResult", "+ Error(error, statusText): AuthResult", "+ CardBlocked(): AuthResult"], []),
    ("Application", "CardValidator", "ci",
        [], ["+ ValidateCardNumber(cardNumber): ValidationResult", "+ ValidatePin(pinCode): ValidationResult"],
        ["ICardValidator"]),
    ("Application", "CardAuthService", "ci",
        ["- MaxAttempts: int = 3", "- cardRepository: ICardRepository",
         "- cardStorage: ICardStorageRepository", "- cardValidator: ICardValidator",
         "- failedAttempts: Dictionary&lt;String,int&gt;"],
        ["+ Authenticate(cardNumber, pinCode): AuthResult", "+ IsCardBlocked(cardNumber): bool"],
        ["ICardAuthService"]),
    ("Application", "DefaultNominalProvider", "ci",
        ["- nominals: ReadOnlyCollection&lt;int&gt;"], ["+ Nominals: ReadOnlyCollection&lt;int&gt;"],
        ["INominalProvider"]),
    ("Application", "ViewModelFactory", "ci",
        ["- serviceProvider: IServiceProvider"], ["+ Create&lt;T&gt;(args): T"], ["IViewModelFactory"]),
    ("Application", "Navigator", "ci",
        ["- viewModelFactory: IViewModelFactory", "- currentView: object?"],
        ["+ CurrentView: object?", "+ Navigate&lt;TViewModel&gt;(args): void"], ["INavigator"]),

    ("Infrastructure", "ExcelHelper", "st",
        ["+ GetCellString(ws, row, col): String?", "+ GetCellDecimal(ws, row, col): decimal",
         "+ GetCellInt(ws, row, col): int", "+ SetCell(ws, row, col, value)", "+ ClearCell(ws, row, col)"], [], []),
    ("Infrastructure", "MoneyStorageData", "ci",
        ["- data: Dictionary&lt;int,int&gt;"],
        ["+ Sum: int", "+ Add(nominal, count): void", "+ GetCount(nominal): int",
         "+ Remove(nominal, count): bool", "+ Clear(): void", "+ GetAll(): IEnumerable"],
        ["IMoneyStorageData"]),
    ("Infrastructure", "ExcelCardRepository", "ci",
        ["- filePath: String"], ["+ GetCardByNumber(cardNumber): Card?"], ["ICardRepository"]),
    ("Infrastructure", "CardStorageRepository", "ci",
        ["- cards: List&lt;Card&gt;", "- filePath: String"],
        ["+ Count: int", "+ Cards: IEnumerable&lt;Card&gt;", "+ GetCardByNumber(cardNumber): Card?",
         "+ AddCard(card): bool", "+ RemoveCard(cardNumber): bool", "+ Clear(): void"],
        ["ICardStorageRepository"]),
    ("Infrastructure", "MoneyStorageRepository", "ci",
        ["- storage: IMoneyStorageData", "- nominalProvider: INominalProvider", "- filePath: String"],
        ["+ SumMoney(): int", "+ GetCountByNominal(nominal): int", "+ TakeMoney(amount): void",
         "+ AddMoney(nominal, count): void", "+ RemoveMoney(nominal, count): bool",
         "+ ClearStorage(): int", "+ Reload(): void"],
        ["IMoneyStorageRepository"]),
    ("Infrastructure", "ExcelPrinter", "ci",
        ["- outputPath: String"],
        ["+ SaveWithdrawDoc(amount, card, date): String", "+ SaveBalanceDoc(card, date): String"],
        ["IReceiptPrinter"]),

    ("Presentation", "SimpleCommand", "ci",
        ["- execute: Action", "- canExecute: Func&lt;bool&gt;?"],
        ["+ CanExecute(parameter): bool", "+ Execute(parameter): void", "+ RaiseCanExecuteChanged(): void"],
        ["ICommand"]),
    ("Presentation", "BaseViewModel", "ab",
        ["# PropertyChanged: Event"],
        ["# OnPropertyChanged(propertyName): void", "# SetProperty&lt;T&gt;(field, value, name): bool"], []),
    ("Presentation", "BlockedCardViewModel", "ci",
        ["- cardNumber: String", "- holderName: String", "- balance: decimal", "- pinCode: String"],
        ["+ MaskedCardNumber: String"], ["BaseViewModel"]),
    ("Presentation", "MoneyEntryViewModel", "ci",
        ["- nominalProvider: INominalProvider", "- amount: int", "- count: int"],
        ["+ Amount: int", "+ Count: int", "+ Subtotal: int"], ["BaseViewModel"]),
    ("Presentation", "CardEntryViewModel", "ci",
        ["- authService: ICardAuthService", "- navigation: INavigator"],
        ["+ CardNumber: String", "+ PinCode: String", "+ LoginCommand: ICommand"], ["BaseViewModel"]),
    ("Presentation", "MainMenuViewModel", "ci",
        ["- card: Card", "- navigation: INavigator"],
        ["+ MaskedCardNumber: String", "+ ShowCommand: ICommand", "+ GetCommand: ICommand",
         "+ ExitCommand: ICommand"], ["BaseViewModel"]),
    ("Presentation", "ServiceViewModel", "ci",
        ["- navigation: INavigator"],
        ["+ MoneyStorageCommand: ICommand", "+ CardStorageCommand: ICommand", "+ BackCommand: ICommand"],
        ["BaseViewModel"]),
    ("Presentation", "CardFormViewModel", "ab",
        ["# card: Card", "# navigation: INavigator"],
        ["# ActionButtonText: String", "# CanExecuteAction: bool", "# ExecuteAction(): void",
         "# OnPrintReceipt(): void", "+ BackCommand: ICommand", "+ ActionCommand: ICommand",
         "+ PrintReceipt: bool", "+ MessageText: String", "+ MaskedCardNumber: String"],
        ["BaseViewModel"]),
    ("Presentation", "GetFormViewModel", "ci",
        ["- printer: IReceiptPrinter", "- moneyStorage: IMoneyStorageRepository", "- withdrawAmount: String"],
        ["+ WithdrawAmount: String", "+ CanWithdraw: bool", "+ ActionButtonText: String",
         "+ ExecuteAction(): void"], ["CardFormViewModel"]),
    ("Presentation", "ShowFormViewModel", "ci",
        ["- printer: IReceiptPrinter"],
        ["+ ActionButtonText: String", "+ ExecuteAction(): void"], ["CardFormViewModel"]),
    ("Presentation", "MoneyStorageViewModel", "ci",
        ["- reader: IMoneyStorageReader", "- writer: IMoneyStorageWriter", "- reloader: IMoneyStorageReloader",
         "- navigation: INavigator"],
        ["+ MoneyEntries: ObservableCollection", "+ TotalText: String", "+ LoadAllCommand: ICommand",
         "+ UnloadAllCommand: ICommand", "+ ClearCommand: ICommand"], ["BaseViewModel"]),
    ("Presentation", "CardStorageViewModel", "ci",
        ["- reader: ICardStorageReader", "- writer: ICardStorageWriter", "- navigation: INavigator"],
        ["+ Cards: ObservableCollection", "+ CountText: String", "+ ClearCommand: ICommand"],
        ["BaseViewModel"]),
    ("Presentation", "MainWindow", "ci",
        [], ["+ NavigationService: INavigator"], []),
]

EDGES = [
    ("CardAuthService", "ICardRepository", "dep"),
    ("CardAuthService", "ICardStorageRepository", "dep"),
    ("CardAuthService", "ICardValidator", "dep"),
    ("CardAuthService", "AuthResult", "dep"),
    ("CardValidator", "ValidationResult", "dep"),
    ("Navigator", "IViewModelFactory", "dep"),
    ("MoneyStorageRepository", "IMoneyStorageData", "dep"),
    ("CardEntryViewModel", "ICardAuthService", "dep"),
    ("CardEntryViewModel", "INavigator", "dep"),
    ("MainMenuViewModel", "INavigator", "dep"),
    ("ServiceViewModel", "INavigator", "dep"),
    ("CardFormViewModel", "INavigator", "dep"),
    ("GetFormViewModel", "IReceiptPrinter", "dep"),
    ("GetFormViewModel", "IMoneyStorageRepository", "dep"),
    ("ShowFormViewModel", "IReceiptPrinter", "dep"),
    ("MoneyStorageViewModel", "IMoneyStorageReader", "dep"),
    ("MoneyStorageViewModel", "IMoneyStorageWriter", "dep"),
    ("MoneyStorageViewModel", "IMoneyStorageReloader", "dep"),
    ("MoneyStorageViewModel", "MoneyEntryViewModel", "agg"),
    ("CardStorageViewModel", "ICardStorageReader", "dep"),
    ("CardStorageViewModel", "ICardStorageWriter", "dep"),
    ("CardStorageViewModel", "BlockedCardViewModel", "agg"),
    ("BlockedCardViewModel", "Card", "dep"),
    ("ExcelCardRepository", "Card", "dep"),
    ("CardStorageRepository", "Card", "dep"),
    ("ExcelPrinter", "Card", "dep"),
]

# ---------------------------------------------------------------------------
CLS_W = 250
ROW_H = 19
HEAD_H = 34
SEP_H = 6
GAP_X = 24
GAP_Y = 26
LABEL_H = 42
PAD = 26

LAYER_COLORS = {
    'Domain':         ('#D9EAD3', '#2E6B27', '#F4FAF3'),
    'Application':    ('#CFE2F3', '#1F4E79', '#F1F7FD'),
    'Infrastructure': ('#FCE5CD', '#8A4B08', '#FEF7EF'),
    'Presentation':   ('#EAD1DC', '#7A3E5C', '#FBF4F7'),
}

def class_height(fields, methods, typ):
    hdr = HEAD_H + (16 if typ in ('in', 'ab', 'st') else 0)
    h = hdr + (len(fields) + len(methods)) * ROW_H
    if fields and methods:
        h += SEP_H
    return h

def layout():
    groups = {}
    for item in CLASSES:
        groups.setdefault(item[0], []).append(item[1:])
    order = ['Domain', 'Application', 'Infrastructure', 'Presentation']
    cols = {'Domain': 1, 'Application': 5, 'Infrastructure': 3, 'Presentation': 4}

    layers = {}   # layer -> (x,y,w,h)
    boxes = {}    # name -> (x,y,w,h)
    cur_y = 30
    for layer in order:
        items = groups[layer]
        colN = cols[layer]
        dims = []
        for (name, typ, fields, methods, bases) in items:
            w = CLS_W + (24 if typ == 'in' else 0)
            if len(bases) > 1:
                w += 30
            dims.append((name, typ, fields, methods, bases, w, class_height(fields, methods, typ)))
        rows, cur = [], []
        for d in dims:
            cur.append(d)
            if len(cur) == colN:
                rows.append(cur); cur = []
        if cur:
            rows.append(cur)
        cell_w = max(d[5] for d in dims) + GAP_X
        yy = 0
        positions = []
        for r in rows:
            rh = max(d[6] for d in r)
            for j, d in enumerate(r):
                positions.append((d[0], j * cell_w, yy, d[5], d[6]))
            yy += rh + GAP_Y
        content_w = colN * cell_w - GAP_X
        layer_w = content_w + PAD * 2
        layer_h = yy - GAP_Y + PAD * 2 + LABEL_H
        lx, ly = 30, cur_y
        layers[layer] = (lx, ly, layer_w, layer_h)
        for (name, lx0, ly0, w, h) in positions:
            boxes[name] = (lx + PAD + lx0, ly + LABEL_H + PAD + ly0, w, h)
        cur_y += layer_h + 46
    return order, layers, boxes

ORDER, LAYERS, BOXES = layout()
TYPE = {c[1]: c[2] for c in CLASSES}
BASES = {c[1]: c[5] for c in CLASSES}
DATA = {c[1]: c for c in CLASSES}

# ---------------------------------------------------------------------------
# DRAWIO
# ---------------------------------------------------------------------------
def build_drawio():
    cnt = [0]
    def nid():
        cnt[0] += 1
        return f"cell_{cnt[0]}"

    cells = []
    # фоновые слои (рисуются первыми = позади)
    for layer in ORDER:
        lx, ly, lw, lh = LAYERS[layer]
        fill, stroke, bg = LAYER_COLORS[layer]
        cells.append(
            f'<mxCell id="{nid()}" value="{esc_attr(layer)}" style="rounded=1;whiteSpace=wrap;'
            f'html=1;fillColor={bg};strokeColor={stroke};strokeWidth=2;fontStyle=1;fontSize=18;'
            f'fontColor={stroke};align=center;verticalAlign=top;spacingTop=8;" vertex="1" parent="1">'
            f'<mxGeometry x="{lx}" y="{ly}" width="{lw}" height="{lh}" as="geometry"/></mxCell>')

    # классы
    cid = {}
    for i, item in enumerate(CLASSES):
        cid[item[1]] = f"cls_{i+1}"
    for _layer, name, typ, fields, methods, bases in CLASSES:
        ax, ay, w, h = BOXES[name]
        layer = _layer
        fill, stroke, bg = LAYER_COLORS[layer]
        hdr = HEAD_H + (16 if typ in ('in', 'ab', 'st') else 0)
        style = (f'swimlane;collapsible=0;startSize={hdr};marginBottom=0;marginTop=0;'
                 f'html=1;fillColor={fill};strokeColor={stroke};rounded=1;'
                 f'align=center;verticalAlign=top;spacingLeft=8;spacingRight=8;'
                 f'fontSize=14;fontColor=#000000;fontStyle=1;')
        if typ == 'in':
            style += 'dashed=1;fillColor=#FFFFFF;'
        if typ == 'ab':
            style += 'fontStyle=3;'
        if typ == 'st':
            style += 'rounded=0;'
        prefix = ('&lt;i&gt;«interface»&lt;/i&gt;&lt;br&gt;' if typ == 'in'
                  else ('&lt;i&gt;«abstract»&lt;/i&gt;&lt;br&gt;' if typ == 'ab'
                        else ('«static»&lt;br&gt;' if typ == 'st' else '')))
        cells.append(
            f'<mxCell id="{cid[name]}" value="{prefix}{esc_attr(name)}" style="{style}" '
            f'vertex="1" parent="1">'
            f'<mxGeometry x="{ax}" y="{ay}" width="{w}" height="{h}" as="geometry"/></mxCell>')
        yy = hdr
        for fld in fields:
            cells.append(
                f'<mxCell id="{nid()}" value="{esc_attr(fld)}" style="text;html=1;align=left;'
                f'verticalAlign=middle;spacingLeft=10;spacingRight=4;rotatable=0;fillColor=none;'
                f'strokeColor=none;fontSize=12;fontColor=#000000;whiteSpace=wrap;overflow=hidden;" '
                f'vertex="1" parent="{cid[name]}">'
                f'<mxGeometry y="{yy}" width="{w}" height="{ROW_H}" as="geometry"/></mxCell>')
            yy += ROW_H
        if fields and methods:
            cells.append(
                f'<mxCell id="{nid()}" value="" style="line;strokeWidth=0.8;strokeColor=#181818;'
                f'fillColor=none;points=[];" vertex="1" parent="{cid[name]}">'
                f'<mxGeometry y="{yy}" width="{w}" height="{SEP_H}" as="geometry"/></mxCell>')
            yy += SEP_H
        for mt in methods:
            cells.append(
                f'<mxCell id="{nid()}" value="{esc_attr(mt)}" style="text;html=1;align=left;'
                f'verticalAlign=middle;spacingLeft=10;spacingRight=4;rotatable=0;fillColor=none;'
                f'strokeColor=none;fontSize=12;fontColor=#000000;whiteSpace=wrap;overflow=hidden;" '
                f'vertex="1" parent="{cid[name]}">'
                f'<mxGeometry y="{yy}" width="{w}" height="{ROW_H}" as="geometry"/></mxCell>')
            yy += ROW_H

    # рёбра: наследование / реализация
    REALIZ = "endArrow=block;endFill=0;endSize=14;dashed=1;html=1;strokeColor=#333333;"
    INHERIT = "endArrow=block;endFill=1;endSize=12;html=1;strokeColor=#333333;"
    DEP = "endArrow=open;endFill=0;endSize=10;dashed=1;html=1;strokeColor=#444444;"
    AGG = "endArrow=none;startArrow=diamond;startFill=0;startSize=14;html=1;strokeColor=#444444;"
    def ports(a, b):
        ax, ay, aw, ah = BOXES[a]
        bx, by, bw, bh = BOXES[b]
        dx = (bx + bw/2) - (ax + aw/2)
        dy = (by + bh/2) - (ay + ah/2)
        if abs(dx) >= abs(dy):
            ex, ey = (1, 0.5) if dx >= 0 else (0, 0.5)
            nx, ny = (0, 0.5) if dx >= 0 else (1, 0.5)
        else:
            ex, ey = (0.5, 1) if dy >= 0 else (0.5, 0)
            nx, ny = (0.5, 0) if dy >= 0 else (0.5, 1)
        return (f'exitX={ex};exitY={ey};exitDx=0;exitDy=0;'
                f'entryX={nx};entryY={ny};entryDx=0;entryDy=0;')

    for name, bases in BASES.items():
        for b in bases:
            if b not in cid:
                continue
            style = REALIZ if TYPE.get(b) == 'in' else INHERIT
            cells.append(
                f'<mxCell id="{nid()}" value="" style="{style}{ports(name, b)}" edge="1" '
                f'parent="1" source="{cid[name]}" target="{cid[b]}">'
                f'<mxGeometry relative="1" as="geometry"/></mxCell>')
    for (frm, to, kind) in EDGES:
        if frm not in cid or to not in cid:
            continue
        style = DEP if kind == 'dep' else AGG
        cells.append(
            f'<mxCell id="{nid()}" value="" style="{style}{ports(frm, to)}" edge="1" '
            f'parent="1" source="{cid[frm]}" target="{cid[to]}">'
            f'<mxGeometry relative="1" as="geometry"/></mxCell>')

    body = '\n        '.join(cells)
    return (
        '<mxfile host="app.diagrams.net" agent="MultiTool" version="24.7.17" type="device">'
        '<diagram id="kostyabank-classes" name="KostyaBank — Class Diagram (layers)">'
        '<mxGraphModel dx="1400" dy="800" grid="1" gridSize="10" guides="1" tooltips="1" '
        'connect="1" arrows="1" fold="1" page="1" pageScale="1" pageWidth="2400" '
        'pageHeight="3200" math="0" shadow="0">'
        '<root><mxCell id="0"/><mxCell id="1" parent="0"/>'
        f'{body}'
        '</root></mxGraphModel></diagram></mxfile>')

# ---------------------------------------------------------------------------
# SVG-превью (для визуальной проверки)
# ---------------------------------------------------------------------------
def build_svg():
    maxx = max(x + w for (x, y, w, h) in BOXES.values())
    maxy = max(y + h for (x, y, w, h) in BOXES.values())
    W = int(maxx + 60); Hh = int(maxy + 60)
    out = [f'<svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="{Hh}" '
           f'viewBox="0 0 {W} {Hh}" font-family="Segoe UI, Arial, sans-serif">',
           f'<rect width="{W}" height="{Hh}" fill="#ffffff"/>',
           '<defs>'
           '<marker id="m-open" viewBox="0 0 14 14" refX="13" refY="7" markerWidth="14" markerHeight="14" orient="auto">'
           '<path d="M1 1 L13 7 L1 13" fill="none" stroke="#666666" stroke-width="1.4"/></marker>'
           '<marker id="m-hollow" viewBox="0 0 16 16" refX="15" refY="8" markerWidth="16" markerHeight="16" orient="auto">'
           '<path d="M1 1 L15 8 L1 15 Z" fill="#FFFFFF" stroke="#333333" stroke-width="1.4"/></marker>'
           '<marker id="m-filled" viewBox="0 0 16 16" refX="15" refY="8" markerWidth="16" markerHeight="16" orient="auto">'
           '<path d="M1 1 L15 8 L1 15 Z" fill="#333333" stroke="#333333" stroke-width="1.2"/></marker>'
           '<marker id="m-diamond" viewBox="0 0 18 12" refX="1" refY="6" markerWidth="18" markerHeight="12" orient="auto">'
           '<path d="M1 6 L9 1 L17 6 L9 11 Z" fill="#FFFFFF" stroke="#555555" stroke-width="1.3"/></marker>'
           '</defs>']
    # слои
    for layer in ORDER:
        lx, ly, lw, lh = LAYERS[layer]
        fill, stroke, bg = LAYER_COLORS[layer]
        out.append(f'<rect x="{lx}" y="{ly}" width="{lw}" height="{lh}" rx="14" '
                   f'fill="{bg}" stroke="{stroke}" stroke-width="2"/>')
        out.append(f'<text x="{lx+lw/2}" y="{ly+28}" text-anchor="middle" font-size="18" '
                   f'font-weight="bold" fill="{stroke}">{esc(layer)}</text>')
    # рёбра: от границы до границы, со стрелками UML
    def edge_points(a, b, gap=3.0):
        ax, ay, aw, ah = BOXES[a]
        bx, by, bw, bh = BOXES[b]
        acx, acy = ax + aw/2, ay + ah/2
        bcx, bcy = bx + bw/2, by + bh/2
        dx, dy = bcx - acx, bcy - acy
        if dx == 0 and dy == 0:
            return acx, acy, bcx, bcy
        sa = min((aw/2 + gap)/abs(dx) if dx else float('inf'),
                 (ah/2 + gap)/abs(dy) if dy else float('inf'))
        sb = min((bw/2 + gap)/abs(dx) if dx else float('inf'),
                 (bh/2 + gap)/abs(dy) if dy else float('inf'))
        return acx + dx*sa, acy + dy*sa, bcx - dx*sb, bcy - dy*sb

    for name, bases in BASES.items():
        for b in bases:
            if b in BOXES:
                x1, y1, x2, y2 = edge_points(name, b)
                if TYPE.get(b) == 'in':
                    out.append(f'<line x1="{x1:.1f}" y1="{y1:.1f}" x2="{x2:.1f}" y2="{y2:.1f}" '
                               f'stroke="#333333" stroke-width="1.2" stroke-dasharray="7 4" '
                               f'marker-end="url(#m-hollow)"/>')
                else:
                    out.append(f'<line x1="{x1:.1f}" y1="{y1:.1f}" x2="{x2:.1f}" y2="{y2:.1f}" '
                               f'stroke="#333333" stroke-width="1.2" marker-end="url(#m-filled)"/>')
    for (frm, to, kind) in EDGES:
        if frm in BOXES and to in BOXES:
            x1, y1, x2, y2 = edge_points(frm, to)
            if kind == 'agg':
                out.append(f'<line x1="{x1:.1f}" y1="{y1:.1f}" x2="{x2:.1f}" y2="{y2:.1f}" '
                           f'stroke="#555555" stroke-width="1.1" marker-start="url(#m-diamond)"/>')
            else:
                out.append(f'<line x1="{x1:.1f}" y1="{y1:.1f}" x2="{x2:.1f}" y2="{y2:.1f}" '
                           f'stroke="#666666" stroke-width="1" stroke-dasharray="4 3" '
                           f'marker-end="url(#m-open)"/>')
    # классы
    for _layer, name, typ, fields, methods, bases in CLASSES:
        ax, ay, w, h = BOXES[name]
        layer = _layer
        fill, stroke, bg = LAYER_COLORS[layer]
        boxfill = '#ffffff' if typ == 'in' else fill
        dash = ' stroke-dasharray="6 4"' if typ == 'in' else ''
        out.append(f'<rect x="{ax}" y="{ay}" width="{w}" height="{h}" rx="10" '
                   f'fill="{boxfill}" stroke="{stroke}" stroke-width="1.5"{dash}/>')
        hdr = HEAD_H + (16 if typ in ('in', 'ab', 'st') else 0)
        out.append(f'<line x1="{ax}" y1="{ay+hdr}" x2="{ax+w}" y2="{ay+hdr}" '
                   f'stroke="{stroke}" stroke-width="1"/>')
        cy = ay + hdr / 2
        if typ == 'in':
            out.append(f'<text x="{ax+w/2}" y="{cy-4}" text-anchor="middle" '
                       f'font-size="10" fill="#666" font-style="italic">«interface»</text>')
            out.append(f'<text x="{ax+w/2}" y="{cy+12}" text-anchor="middle" '
                       f'font-size="13" font-weight="bold">{esc(name)}</text>')
        elif typ == 'ab':
            out.append(f'<text x="{ax+w/2}" y="{cy-4}" text-anchor="middle" '
                       f'font-size="10" fill="#666" font-style="italic">«abstract»</text>')
            out.append(f'<text x="{ax+w/2}" y="{cy+12}" text-anchor="middle" '
                       f'font-size="13" font-weight="bold" font-style="italic">{esc(name)}</text>')
        else:
            out.append(f'<text x="{ax+w/2}" y="{cy+4}" text-anchor="middle" '
                       f'font-size="13" font-weight="bold">{esc(name)}</text>')
        yy = ay + hdr + 14
        for fld in fields:
            out.append(f'<text x="{ax+10}" y="{yy}" font-size="11" fill="#111">{esc(fld)}</text>')
            yy += ROW_H
        if fields and methods:
            out.append(f'<line x1="{ax}" y1="{yy-10}" x2="{ax+w}" y2="{yy-10}" '
                       f'stroke="#999" stroke-width="0.8"/>')
            yy += 2
        for mt in methods:
            out.append(f'<text x="{ax+10}" y="{yy}" font-size="11" fill="#111">{esc(mt)}</text>')
            yy += ROW_H
    out.append('</svg>')
    return '\n'.join(out)

with open('diagramm class (layers).drawio', 'w', encoding='utf-8') as f:
    f.write(build_drawio())
with open('_preview.svg', 'w', encoding='utf-8') as f:
    f.write(build_svg())
print("drawio + svg OK; classes:", len(CLASSES))