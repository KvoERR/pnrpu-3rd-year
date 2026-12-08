#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Диаграмма классов ИСХОДНОЙ системы KostyaBank (коммит e493bd6) + SVG-превью."""

import html as H

def esc(s):
    return H.escape(str(s), quote=True).replace('\n', '&#10;')
def esc_text(s):
    return H.escape(str(s), quote=True)

# (группа, имя, тип, поля, методы, bases)
CLASSES = [
    # ---------------- Models ----------------
    ("Models", "Card", "ci",
        ["+ CardNumber: String", "+ HolderName: String", "+ Balance: decimal", "+ PinCode: String"],
        ["+ IsValid: bool", "+ ErrorMessage: String?"], []),
    ("Models", "Computer", "ci",
        ["- filePath: String"],
        ["+ GetCardByNumber(cardNumber): Card?", "- LoadFromExcel(): List&lt;Card&gt;"], []),
    ("Models", "CardStorage", "ci",
        ["- cards: List&lt;Card&gt;", "- filePath: String"],
        ["+ Cards: IEnumerable&lt;Card&gt;", "+ Count: int", "+ GetCardByNumber(cardNumber): Card?",
         "+ AddCard(card): bool", "+ RemoveCard(cardNumber): bool", "+ Clear(): void",
         "- LoadFromExcel(): void", "- SaveToExcel(): void"], []),
    ("Models", "Money", "ci",
        ["- amount: int", "- count: int", "+ PossibleAmounts: List&lt;int&gt;"],
        ["+ Amount: int", "+ Count: int", "+ Subtotal: int"], ["INotifyPropertyChanged"]),
    ("Models", "MoneyStorage", "ci",
        ["- money: Dictionary&lt;int,int&gt;", "- filePath: String"],
        ["+ Money: List&lt;Money&gt;", "+ SumMoney(): int", "+ GetCash(): int", "+ ClearStorage(): int",
         "+ TakeMoney(amount): int", "+ ReloadFromExcel(): void", "+ GetCountByNominal(nominal): int",
         "+ AddMoney(nominal, count): void", "+ RemoveMoney(nominal, count): bool",
         "- LoadFromExcel(): void", "- SaveToExcel(): void"], []),
    ("Models", "Printer", "ci",
        ["- outputPath: String"],
        ["+ SaveWithdrawDoc(amount, card, date): String", "+ SaveBalanceDoc(card, date): String"], []),

    # ---------------- ViewModels ----------------
    ("ViewModels", "BaseViewModel", "ab",
        ["+ PropertyChanged: Event"],
        ["# OnPropertyChanged(name): void", "# SetProperty&lt;T&gt;(field, value, name): bool"],
        ["INotifyPropertyChanged"]),
    ("ViewModels", "SimpleCommand", "ci",
        ["- execute: Action", "- canExecute: Func&lt;bool&gt;?"],
        ["+ CanExecute(parameter): bool", "+ Execute(parameter): void", "+ RaiseCanExecuteChanged(): void"],
        ["ICommand"]),
    ("ViewModels", "AppViewModel", "ci",
        ["- currentView: object", "+ MoneyStorage: MoneyStorage"],
        ["+ CurrentView: object", "+ ShowCardEntry(): void", "+ ShowMainMenu(card): void",
         "+ ShowGetForm(card): void", "+ ShowShowForm(card): void", "+ ShowServiceView(): void",
         "+ ShowMoneyStorage(): void", "+ ShowCardStorage(): void", "+ ExitApp(): void"],
        ["BaseViewModel"]),
    ("ViewModels", "CardEntryViewModel", "ci",
        ["- computer: Computer", "- cardStorage: CardStorage", "- appViewModel: AppViewModel",
         "- failedAttempts: int"],
        ["+ CardNumber: String", "+ PinCode: String", "+ StatusText: String", "+ ErrorText: String",
         "+ ShowError: bool", "+ CanLogin: bool", "+ LoginCommand: ICommand",
         "- ExecuteLogin(): void", "- UpdateStatus(): void"], ["BaseViewModel"]),
    ("ViewModels", "CardFormViewModel", "ab",
        ["# card: Card", "# appViewModel: AppViewModel"],
        ["+ CardNumber: String", "+ MaskedCardNumber: String", "+ HolderName: String", "+ Balance: decimal",
         "+ BackCommand: ICommand", "+ ActionCommand: ICommand", "+ ActionButtonText: String",
         "+ CanExecuteAction: bool", "+ PrintReceipt: bool", "+ MessageText: String",
         "# ExecuteAction(): void", "# OnPrintReceipt(): void", "# ShowMessage(text): void"],
        ["BaseViewModel"]),
    ("ViewModels", "GetFormViewModel", "ci",
        ["- printer: Printer", "- appViewModel: AppViewModel", "- withdrawAmount: String"],
        ["+ WithdrawAmount: String", "+ CanWithdraw: bool", "+ ActionButtonText: String",
         "+ CanExecuteAction: bool", "# ExecuteAction(): void", "# OnPrintReceipt(): void"],
        ["CardFormViewModel"]),
    ("ViewModels", "ShowFormViewModel", "ci",
        ["- printer: Printer"],
        ["+ ActionButtonText: String", "+ CanExecuteAction: bool", "# ExecuteAction(): void",
         "# OnPrintReceipt(): void"], ["CardFormViewModel"]),
    ("ViewModels", "MainMenuViewModel", "ci",
        ["- card: Card", "- appViewModel: AppViewModel"],
        ["+ CardNumber: String", "+ MaskedCardNumber: String", "+ HolderName: String", "+ Balance: decimal",
         "+ ShowCommand: ICommand", "+ GetCommand: ICommand", "+ ExitCommand: ICommand"],
        ["BaseViewModel"]),
    ("ViewModels", "ServiceViewModel", "ci",
        ["- appViewModel: AppViewModel", "- card: Card"],
        ["+ StatusText: String", "+ BackCommand: ICommand", "+ MoneyStorageCommand: ICommand",
         "+ CardStorageCommand: ICommand"], ["BaseViewModel"]),
    ("ViewModels", "MoneyStorageViewModel", "ci",
        ["- moneyStorage: MoneyStorage", "- appViewModel: AppViewModel"],
        ["+ MoneyEntries: ObservableCollection&lt;Money&gt;", "+ TotalText: String", "+ StatusText: String",
         "+ StatusVisibility: Visibility", "+ BackCommand: ICommand", "+ LoadAllCommand: ICommand",
         "+ UnloadAllCommand: ICommand", "+ ClearCommand: ICommand", "- ReloadFromExcel(): void"],
        ["BaseViewModel"]),
    ("ViewModels", "CardStorageViewModel", "ci",
        ["- cardStorage: CardStorage", "- appViewModel: AppViewModel"],
        ["+ Cards: ObservableCollection&lt;Card&gt;", "+ CountText: String", "+ StatusText: String",
         "+ StatusVisibility: Visibility", "+ BackCommand: ICommand", "+ ClearCommand: ICommand"],
        ["BaseViewModel"]),

    # ---------------- Views и запуск ----------------
    ("Views и запуск", "MainWindow", "ci",
        [], ["+ обработчик клавиши S → ShowServiceView()"], []),
    ("Views и запуск", "App", "ci",
        [], ["+ OnStartup(e): void"], []),
    ("Views и запуск", "Log", "st",
        [], ["+ Write(msg): void"], []),

    # ---------------- .NET-интерфейсы ----------------
    (".NET-интерфейсы", "INotifyPropertyChanged", "in",
        ["+ PropertyChanged: Event"], [], []),
    (".NET-интерфейсы", "ICommand", "in",
        ["+ CanExecute(parameter): bool", "+ Execute(parameter): void"], [], []),
]

EDGES = [
    # модели зависят от Card / Money / EPPlus
    ("Computer", "Card", "dep"),
    ("CardStorage", "Card", "dep"),
    ("Printer", "Card", "dep"),
    ("MoneyStorage", "Money", "dep"),
    # AppViewModel владеет MoneyStorage и создаёт все ViewModel
    ("AppViewModel", "MoneyStorage", "agg"),
    ("AppViewModel", "CardEntryViewModel", "dep"),
    ("AppViewModel", "MainMenuViewModel", "dep"),
    ("AppViewModel", "GetFormViewModel", "dep"),
    ("AppViewModel", "ShowFormViewModel", "dep"),
    ("AppViewModel", "ServiceViewModel", "dep"),
    ("AppViewModel", "MoneyStorageViewModel", "dep"),
    ("AppViewModel", "CardStorageViewModel", "dep"),
    ("AppViewModel", "Log", "dep"),
    # зависимости ViewModel
    ("CardEntryViewModel", "Computer", "dep"),
    ("CardEntryViewModel", "CardStorage", "dep"),
    ("CardEntryViewModel", "AppViewModel", "dep"),
    ("CardEntryViewModel", "Card", "dep"),
    ("CardFormViewModel", "Card", "dep"),
    ("CardFormViewModel", "AppViewModel", "dep"),
    ("CardFormViewModel", "SimpleCommand", "dep"),
    ("GetFormViewModel", "Printer", "dep"),
    ("ShowFormViewModel", "Printer", "dep"),
    ("MainMenuViewModel", "Card", "dep"),
    ("MainMenuViewModel", "AppViewModel", "dep"),
    ("ServiceViewModel", "AppViewModel", "dep"),
    ("MoneyStorageViewModel", "MoneyStorage", "dep"),
    ("MoneyStorageViewModel", "Money", "agg"),
    ("MoneyStorageViewModel", "AppViewModel", "dep"),
    ("CardStorageViewModel", "CardStorage", "dep"),
    ("CardStorageViewModel", "Card", "agg"),
    ("CardStorageViewModel", "AppViewModel", "dep"),
    # views/запуск
    ("MainWindow", "AppViewModel", "dep"),
    ("App", "AppViewModel", "dep"),
]

CLS_W = 260
ROW_H = 19
HEAD_H = 34
SEP_H = 6
GAP_X = 24
GAP_Y = 26
LABEL_H = 42
PAD = 26

GROUP_COLORS = {
    'Models':           ('#D9EAD3', '#2E6B27', '#F4FAF3'),
    'ViewModels':       ('#EAD1DC', '#7A3E5C', '#FBF4F7'),
    'Views и запуск':   ('#DDEBF7', '#1F4E79', '#F2F8FD'),
    '.NET-интерфейсы':  ('#FFF2CC', '#7F6000', '#FFF9E6'),
}
ORDER = ['Models', 'ViewModels', 'Views и запуск', '.NET-интерфейсы']
COLS = {'Models': 3, 'ViewModels': 6, 'Views и запуск': 3, '.NET-интерфейсы': 2}

def class_height(fields, methods, typ):
    hdr = HEAD_H + (16 if typ in ('in', 'ab', 'st') else 0)
    h = hdr + (len(fields) + len(methods)) * ROW_H
    if fields and methods:
        h += SEP_H
    return h

GROUPS = {}
for item in CLASSES:
    GROUPS.setdefault(item[0], []).append(item[1:])

def layout():
    layers = {}; boxes = {}
    cur_y = 30
    for layer in ORDER:
        items = GROUPS[layer]; colN = COLS[layer]
        dims = []
        for (name, typ, fields, methods, bases) in items:
            w = CLS_W + (24 if typ == 'in' else 0)
            if len(bases) > 1: w += 30
            dims.append((name, typ, fields, methods, bases, w, class_height(fields, methods, typ)))
        rows, cur = [], []
        for d in dims:
            cur.append(d)
            if len(cur) == colN:
                rows.append(cur); cur = []
        if cur: rows.append(cur)
        cell_w = max(d[5] for d in dims) + GAP_X
        yy = 0; positions = []
        for r in rows:
            rh = max(d[6] for d in r)
            for j, d in enumerate(r):
                positions.append((d[0], j * cell_w, yy, d[5], d[6]))
            yy += rh + GAP_Y
        layer_w = colN * cell_w - GAP_X + PAD * 2
        layer_h = yy - GAP_Y + PAD * 2 + LABEL_H
        lx, ly = 30, cur_y
        layers[layer] = (lx, ly, layer_w, layer_h)
        for (name, lx0, ly0, w, h) in positions:
            boxes[name] = (lx + PAD + lx0, ly + LABEL_H + PAD + ly0, w, h)
        cur_y += layer_h + 46
    return layers, boxes

LAYERS, BOXES = layout()
TYPE = {c[1]: c[2] for c in CLASSES}
BASES = {c[1]: c[5] for c in CLASSES}

def build_drawio():
    cnt = [0]
    def nid():
        cnt[0] += 1; return f"o_{cnt[0]}"
    cells = []
    for layer in ORDER:
        lx, ly, lw, lh = LAYERS[layer]
        fill, stroke, bg = GROUP_COLORS[layer]
        cells.append(
            f'<mxCell id="{nid()}" value="{esc(layer)}" style="rounded=1;whiteSpace=wrap;'
            f'html=1;fillColor={bg};strokeColor={stroke};strokeWidth=2;fontStyle=1;fontSize=18;'
            f'fontColor={stroke};align=center;verticalAlign=top;spacingTop=8;" vertex="1" parent="1">'
            f'<mxGeometry x="{lx}" y="{ly}" width="{lw}" height="{lh}" as="geometry"/></mxCell>')
    cid = {}
    for i, item in enumerate(CLASSES):
        cid[item[1]] = f"ocls_{i+1}"
    for _layer, name, typ, fields, methods, bases in CLASSES:
        ax, ay, w, h = BOXES[name]
        fill, stroke, bg = GROUP_COLORS[_layer]
        hdr = HEAD_H + (16 if typ in ('in', 'ab', 'st') else 0)
        style = (f'swimlane;collapsible=0;startSize={hdr};marginBottom=0;marginTop=0;'
                 f'html=1;fillColor={fill};strokeColor={stroke};rounded=1;'
                 f'align=center;verticalAlign=top;spacingLeft=8;spacingRight=8;'
                 f'fontSize=14;fontColor=#000000;fontStyle=1;')
        if typ == 'in': style += 'dashed=1;fillColor=#FFFFFF;'
        if typ == 'ab': style += 'fontStyle=3;'
        if typ == 'st': style += 'rounded=0;'
        prefix = ('&lt;i&gt;«interface»&lt;/i&gt;&lt;br&gt;' if typ == 'in'
                  else ('&lt;i&gt;«abstract»&lt;/i&gt;&lt;br&gt;' if typ == 'ab'
                        else ('«static»&lt;br&gt;' if typ == 'st' else '')))
        cells.append(
            f'<mxCell id="{cid[name]}" value="{prefix}{esc(name)}" style="{style}" '
            f'vertex="1" parent="1">'
            f'<mxGeometry x="{ax}" y="{ay}" width="{w}" height="{h}" as="geometry"/></mxCell>')
        yy = hdr
        for fld in fields:
            cells.append(
                f'<mxCell id="{nid()}" value="{esc(fld)}" style="text;html=1;align=left;'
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
                f'<mxCell id="{nid()}" value="{esc(mt)}" style="text;html=1;align=left;'
                f'verticalAlign=middle;spacingLeft=10;spacingRight=4;rotatable=0;fillColor=none;'
                f'strokeColor=none;fontSize=12;fontColor=#000000;whiteSpace=wrap;overflow=hidden;" '
                f'vertex="1" parent="{cid[name]}">'
                f'<mxGeometry y="{yy}" width="{w}" height="{ROW_H}" as="geometry"/></mxCell>')
            yy += ROW_H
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
            if b not in cid: continue
            style = REALIZ if TYPE.get(b) == 'in' else INHERIT
            cells.append(
                f'<mxCell id="{nid()}" value="" style="{style}{ports(name, b)}" edge="1" '
                f'parent="1" source="{cid[name]}" target="{cid[b]}">'
                f'<mxGeometry relative="1" as="geometry"/></mxCell>')
    for (frm, to, kind) in EDGES:
        if frm not in cid or to not in cid: continue
        style = DEP if kind == 'dep' else AGG
        cells.append(
            f'<mxCell id="{nid()}" value="" style="{style}{ports(frm, to)}" edge="1" '
            f'parent="1" source="{cid[frm]}" target="{cid[to]}">'
            f'<mxGeometry relative="1" as="geometry"/></mxCell>')
    body = '\n        '.join(cells)
    return ('<mxfile host="app.diagrams.net" agent="MultiTool" version="24.7.17" type="device">'
            '<diagram id="kostyabank-original" name="KostyaBank — исходная система">'
            '<mxGraphModel dx="1400" dy="800" grid="1" gridSize="10" guides="1" tooltips="1" '
            'connect="1" arrows="1" fold="1" page="1" pageScale="1" pageWidth="2400" '
            'pageHeight="3200" math="0" shadow="0">'
            '<root><mxCell id="0"/><mxCell id="1" parent="0"/>'
            f'{body}</root></mxGraphModel></diagram></mxfile>')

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
    for layer in ORDER:
        lx, ly, lw, lh = LAYERS[layer]
        fill, stroke, bg = GROUP_COLORS[layer]
        out.append(f'<rect x="{lx}" y="{ly}" width="{lw}" height="{lh}" rx="14" '
                   f'fill="{bg}" stroke="{stroke}" stroke-width="2"/>')
        out.append(f'<text x="{lx+lw/2}" y="{ly+28}" text-anchor="middle" font-size="18" '
                   f'font-weight="bold" fill="{stroke}">{esc_text(layer)}</text>')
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
    for _layer, name, typ, fields, methods, bases in CLASSES:
        ax, ay, w, h = BOXES[name]
        fill, stroke, bg = GROUP_COLORS[_layer]
        boxfill = '#ffffff' if typ == 'in' else fill
        dash = ' stroke-dasharray="6 4"' if typ == 'in' else ''
        out.append(f'<rect x="{ax}" y="{ay}" width="{w}" height="{h}" rx="10" '
                   f'fill="{boxfill}" stroke="{stroke}" stroke-width="1.5"{dash}/>')
        hdr = HEAD_H + (16 if typ in ('in', 'ab', 'st') else 0)
        out.append(f'<line x1="{ax}" y1="{ay+hdr}" x2="{ax+w}" y2="{ay+hdr}" '
                   f'stroke="{stroke}" stroke-width="1"/>')
        cy = ay + hdr / 2
        if typ in ('in', 'ab'):
            tag = '«interface»' if typ == 'in' else '«abstract»'
            out.append(f'<text x="{ax+w/2}" y="{cy-4}" text-anchor="middle" font-size="10" '
                       f'fill="#666" font-style="italic">{tag}</text>')
            out.append(f'<text x="{ax+w/2}" y="{cy+12}" text-anchor="middle" font-size="13" '
                       f'font-weight="bold" font-style="italic">{esc_text(name)}</text>')
        else:
            out.append(f'<text x="{ax+w/2}" y="{cy+4}" text-anchor="middle" font-size="13" '
                       f'font-weight="bold">{esc_text(name)}</text>')
        yy = ay + hdr + 14
        for fld in fields:
            out.append(f'<text x="{ax+10}" y="{yy}" font-size="11" fill="#111">{esc_text(fld)}</text>')
            yy += ROW_H
        if fields and methods:
            out.append(f'<line x1="{ax}" y1="{yy-10}" x2="{ax+w}" y2="{yy-10}" '
                       f'stroke="#999" stroke-width="0.8"/>')
            yy += 2
        for mt in methods:
            out.append(f'<text x="{ax+10}" y="{yy}" font-size="11" fill="#111">{esc_text(mt)}</text>')
            yy += ROW_H
    out.append('</svg>')
    return '\n'.join(out)

with open('diagramm class original.drawio', 'w', encoding='utf-8') as f:
    f.write(build_drawio())
with open('_orig_preview.svg', 'w', encoding='utf-8') as f:
    f.write(build_svg())
print("original drawio + svg OK; classes:", len(CLASSES), "groups:", len(ORDER))