"""Draws the plugin's pages without the bench, which needs a compiler for this computer: the tiles, the popups and the
keyboard, laid out by the same rules as components/rutx50, in the pixels, fonts and colours of a screen.

    python tools/draw_pages.py <tessera-plugins checkout> <tessera checkout>

writes docs/*.png (1024x600, a 10-inch CrowPanel) and store.png. When the C++ lays out something else, change it here
too; the bench's own pictures (the check on GitHub) are the ones that tell the truth.
"""
import json
import os
import re
import sys
from pathlib import Path

import yaml
from PIL import Image, ImageColor, ImageDraw, ImageFont

HERE = Path(__file__).resolve().parents[1]
PLUGINS, TESSERA = (Path(p).resolve() for p in sys.argv[1:3])
SS = 2  # drawn at twice the size and scaled down, as the glass smooths its edges

LIGHT = dict(PAGE='#E7E7E7', CARD='#FFFFFF', LINE='#DDDDDD', RAISED='#FFFFFF', KEY='#EEEEEE', BUTTON='#D9E6F0',
             TOGGLE='#D7DADF', KNOB='#FFFFFF', INK='#1B1B1B', INK_SOFT='#3A3A3C', MUTED='#616161', OFF='#9E9E9E',
             ON_ACCENT='#FFFFFF', ACCENT='#009FE3', GOOD='#2E7D32', BUSY='#A86200', ALERT='#C62828')
DARK = dict(PAGE='#000000', CARD='#1A1A1A', LINE='#292929', RAISED='#282828', KEY='#2A2A2A', BUTTON='#222B32',
            TOGGLE='#393C41', KNOB='#E8E8E8', INK='#DADADA', INK_SOFT='#BABABA', MUTED='#999999', OFF='#787878',
            ON_ACCENT='#FFFFFF', ACCENT='#0A93D2', GOOD='#66BB6A', BUSY='#FFB74D', ALERT='#EF5350')
ICONS = dict(router=0xF0469, wifi=0xF05A9, phone=0xF03F2, shield=0xF099D, plus=0xF0415, connect=0xF0C54,
             trash=0xF0A79, restart=0xF0709, login=0xF0054, check=0xF012C, down=0xF0140, left=0xF0141, right=0xF0142,
             eye=0xF0208, shift=0xF005D, erase=0xF004D, lock=0xF033E, back=0xF004D, close=0xF0156)


class Screen:
    def __init__(self, w, h, dpi, look, lang):
        self.w, self.h, self.dpi, self.look = w, h, dpi, look
        self.pct = (dpi * 100 + 85) // 170
        self.t = json.loads((HERE / f'translations/{lang}.json').read_text(encoding='utf-8'))['screen']
        self.image = Image.new('RGB', (w * SS, h * SS), look['PAGE'])
        self.d = ImageDraw.Draw(self.image)
        self.sizes = {k: max(8, round(v * dpi / 170)) for k, v in
                      dict(HEADLINE=27, TITLE=18, BODY_LARGE=21, BODY=16, ICON=42, ICON_SMALL=26).items()}
        self.faces = {}

    def px(self, n): return (n * self.pct + 50) // 100
    def mm(self, n): return (self.dpi * n + 12) // 25

    def face(self, f):
        if f not in self.faces:
            name = 'materialdesignicons-webfont' if f.startswith('ICON') else 'Roboto-500' if f in ('HEADLINE', 'TITLE') else 'Roboto-400'
            self.faces[f] = ImageFont.truetype(str(TESSERA / f'fonts/{name}.ttf'), self.sizes[f] * SS)
        return self.faces[f]

    def lh(self, f): return self.sizes[f] if f.startswith('ICON') else round(self.sizes[f] * 1.18)
    def tw(self, s, f): return round(self.face(f).getlength(s) / SS)

    def block(self, x, y, w, h, colour, r=None):
        r = self.px(12) if r is None else r
        self.d.rounded_rectangle((x * SS, y * SS, (x + w) * SS - 1, (y + h) * SS - 1), r * SS, fill=self.look.get(colour, colour))

    def line(self, s, f, colour, x, y, w, h, align='l'):
        """A label of one line in the middle of a row; ends in dots when too long, and says so on the console."""
        if self.tw(s, f) > w:
            print('cut:', s)
            while s and self.tw(s + '...', f) > w: s = s[:-1]
            s += '...'
        ax = {'l': x, 'm': x + w / 2, 'r': x + w}[align]
        self.d.text((ax * SS, (y + h / 2) * SS), s, font=self.face(f), fill=self.look.get(colour, colour), anchor=align + 'm')

    def icon(self, name, colour, x, y, w, h, f='ICON_SMALL'):
        self.line(chr(ICONS[name]), f, colour, x, y, w + 2, h, 'm')

    def wrap(self, s, f, w):
        out, now = [], ''
        for word in s.split(' '):
            longer = f'{now} {word}'.strip()
            if now and self.tw(longer, f) > w: out.append(now); now = word
            else: now = longer
        return out + [now]

    def key(self, x, y, w, h, words, ground, ink, icon=None, f='BODY_LARGE'):
        self.block(x, y, w, h, ground)
        gap, iw = (self.px(10), self.lh('ICON_SMALL')) if icon else (0, 0)
        most = w - 2 * self.px(8) - iw - gap
        tw = min(most, self.tw(words, f) + 2)
        at = x + (w - iw - gap - tw) // 2
        if icon: self.icon(icon, ink, at, y, iw, h)
        self.line(words, f, ink, at + iw + gap, y, tw, h)

    # ---- the tiles
    def tile(self, name, x, y, w, h, states):
        t, px = self.t, self.px
        self.block(x, y, w, h, 'CARD', px(20))
        pad = px(12) + 1
        x, y, w, h = x + pad, y + pad, w - 2 * pad, h - 2 * pad
        icon = self.lh('ICON_SMALL'); head = max(icon, self.lh('HEADLINE'))
        self.icon({'connection': 'router', 'wifi': 'wifi', 'mobile': 'phone', 'access': 'shield'}[name],
                  'GOOD' if name == 'connection' else 'ACCENT', x, y, icon, head)
        self.line(t[name], 'HEADLINE', 'INK', x + icon + px(10), y, w - icon - px(10), head)
        top, room = y + head + px(14), h - head - px(14)
        rows = TILES[name]
        if any(r[3] for r in rows) and w >= px(680):
            half = (w - px(28)) // 2
            self.column([r for r in rows if not r[3]], x, top, half, room, states)
            self.column([r for r in rows if r[3]], x + half + px(28), top, half, room, states)
        else:
            self.column(rows, x, top, w, room, states)

    def least(self, k):
        if k == 'heading': return self.lh('TITLE') + self.px(4)
        if k == 'value': return self.lh('BODY_LARGE') + self.px(8)
        if k == 'note': return self.lh('BODY') + self.lh('BODY_LARGE') + self.px(8)
        return max(self.mm(8), self.lh('BODY_LARGE') + self.px(12))

    def most(self, k):
        if k == 'heading': return self.least(k)
        if k == 'value': return self.mm(13)
        if k == 'note': return self.lh('BODY') + self.lh('BODY_LARGE') * 5 // 2 + self.px(8)
        return self.mm(18)

    def halves(self, r, half):
        words = self.tw(self.t[r[2]], 'BODY_LARGE') + 2 + self.px(10)
        more = dict(press=self.lh('ICON_SMALL') + 2 * self.px(8), password=self.lh('ICON_SMALL') + 2 * self.px(14),
                    switch=self.px(50) + 2 * self.px(14))
        return r[0] in more and words + more[r[0]] <= half

    def fit(self, rows, w, room):
        """The rows that fit, and the indexes of those on the line of the row before them."""
        gap, rows, half = self.px(8), [[r, False] for r in rows], (w - self.px(8)) // 2
        needed = lambda: sum(self.least(r[0]) + gap for r, beside in rows if not beside) - gap
        def drop(goes):
            for i in range(len(rows) - 1, -1, -1):
                if needed() > room and (goes is None or rows[i][0][0] in goes):
                    if i + 1 < len(rows): rows[i + 1][1] = False
                    del rows[i]
        drop(('heading',))
        i = len(rows) - 1
        while i > 0 and needed() > room:
            a, b = rows[i - 1][0], rows[i][0]
            if a[3] == b[3] and self.halves(a, half) and self.halves(b, half): rows[i][1] = True; i -= 1
            i -= 1
        drop(('value', 'note')); drop(None)
        return [r for r, _ in rows], {i for i, (_, beside) in enumerate(rows) if beside}, needed()

    def column(self, rows, x, top, w, room, states):
        gap, half = self.px(8), (w - self.px(8)) // 2
        rows, beside, used = self.fit(rows, w, room)
        heights, spare, grew = [self.least(r[0]) for r in rows], room - used, True
        while grew and spare > 0:
            grew = False
            for i, r in enumerate(rows):
                if i not in beside and spare > 0 and heights[i] < self.most(r[0]): heights[i] += 1; spare -= 1; grew = True
        y = top
        for i, (r, h) in enumerate(zip(rows, heights)):
            if i in beside: continue
            if i + 1 in beside:
                self.row(r, x, y, half, h, states); self.row(rows[i + 1], x + w - half, y, half, h, states)
                y += h + gap
                continue
            self.row(r, x, y, w, h, states)
            if i + 1 < len(rows) and r[0] == 'value' == rows[i + 1][0]:
                self.d.rectangle((x * SS, (y + h + gap // 2) * SS, (x + w) * SS, (y + h + gap // 2) * SS + SS - 1), fill=self.look['LINE'])
            y += h + gap

    def value_font(self, s, w, h):
        return 'HEADLINE' if h >= self.lh('HEADLINE') and self.tw(s, 'HEADLINE') <= w else 'BODY_LARGE'

    def row(self, r, x, y, w, h, states):
        kind, id, label, _, *more = r
        t, px = self.t, self.px
        words, (said, tone) = t[label], states.get(id, ('', None))
        pad, body, large = px(14), self.lh('BODY'), self.lh('BODY_LARGE')
        if kind == 'heading': return self.line(words, 'TITLE', 'MUTED', x, y, w, h)
        if kind == 'value':
            nw = min(w * 11 // 20, self.tw(words, 'BODY_LARGE') + 2)
            self.line(words, 'BODY_LARGE', 'MUTED', x, y, nw, h)
            dot = px(12); room = dot + px(8) if tone else 0
            space = w - nw - px(10) - room; f = self.value_font(said, space, h)
            if tone: self.block(x + w - self.tw(said, f) - room, y + (h - dot) // 2, dot, dot, tone, dot // 2)
            return self.line(said, f, 'INK', x + w - space, y, space, h, 'r')
        if kind == 'note':
            self.line(words, 'BODY', 'MUTED', x, y, w, body)
            for i, l in enumerate(self.wrap(said, 'BODY_LARGE', w)[:2]):
                self.line(l, 'BODY_LARGE', 'INK', x, y + body + px(4) + i * large, w, large)
            return
        if kind == 'press':
            return self.key(x, y, w, h, words, 'BUTTON', 'ALERT' if id in ('restart', 'remove') else 'INK', more[0])
        self.block(x, y, w, h, 'BUTTON')
        if kind == 'switch':
            th, tw, rim = px(28), px(50), px(3); knob = th - 2 * rim; end = tw; on = tone is not None
            self.block(x + w - pad - tw, y + (h - th) // 2, tw, th, tone or 'TOGGLE', th // 2)
            self.block(x + w - pad - tw + (tw - rim - knob if on else rim), y + (h - th) // 2 + rim, knob, knob, 'KNOB', knob // 2)
        else:
            end = self.lh('ICON_SMALL')
            self.icon('down' if kind == 'select' else 'right', 'MUTED', x + w - pad - end, y, end, h)
        inner = w - 2 * pad - end - px(10)
        if h >= body + large + px(10):
            most = max(large, min(self.lh('HEADLINE'), h - body - px(10)))
            at = y + (h - body - most) // 2
            self.line(words, 'BODY', 'MUTED', x + pad, at, inner, body)
            self.line(said, self.value_font(said, inner, most), 'INK' if tone in (None, 'BUSY') else tone, x + pad, at + body, inner, most)
        else:
            nw = min(inner * 11 // 20, self.tw(words, 'BODY_LARGE') + 2)
            self.line(words, 'BODY_LARGE', 'INK', x + pad, y, nw, h)
            self.line(said, 'BODY_LARGE', 'MUTED' if tone in (None, 'BUSY') else tone, x + pad + nw + px(10), y, inner - nw - px(10), h, 'r')

    # ---- a page of tiles on a grid
    def page(self, tiles, states, cols=5, rows=5):
        px, m, gap = self.px, min(16, self.px(16)), min(12, self.px(12))
        bar = px(46)
        self.line('14:32', 'BODY_LARGE', 'INK', 0, m // 2, self.w, bar, 'm')
        top = m // 2 + bar
        cw, ch = (self.w - 2 * m - (cols - 1) * gap) / cols, (self.h - top - m - (rows - 1) * gap) / rows
        for name, c, r, cs, rs in tiles:
            self.tile(name, round(m + c * (cw + gap)), round(top + r * (ch + gap)), round(cs * cw + (cs - 1) * gap),
                      round(rs * ch + (rs - 1) * gap), states)
        return self

    # ---- the popups
    def popup(self, w, height):
        self.image = Image.blend(self.image, Image.new('RGB', self.image.size, '#101820'), 0.6)
        self.d = ImageDraw.Draw(self.image)
        pad = self.px(22)
        x, y = (self.w - w) // 2, (self.h - height - 2 * pad) // 2
        self.block(x, y, w, height + 2 * pad, 'RAISED', self.px(24))
        key = self.px(56)
        self.block(x + w - pad - key, y + pad, key, key, 'KEY', key // 2)
        self.icon('close', 'INK', x + w - pad - key, y + pad, key, key)
        return x + pad, y + pad, w - 2 * pad, key

    def ask(self, title, text, yes, danger):
        px, w = self.px, self.w * 2 // 5
        room, gap, kh = w - 2 * px(22), px(16), self.mm(10)
        lines = self.wrap(text, 'BODY_LARGE', room - px(8)); th = len(lines) * self.lh('BODY_LARGE') * 7 // 6
        x, y, room, key = self.popup(w, px(56) + gap + th + gap + gap // 2 + kh)
        self.line(title, 'HEADLINE', 'INK', x, y, room - key - px(12), key)
        for i, l in enumerate(lines):
            self.line(l, 'BODY_LARGE', 'INK_SOFT', x, y + key + gap + i * self.lh('BODY_LARGE') * 7 // 6, room, self.lh('BODY_LARGE'))
        ky, kw = y + key + gap + th + gap + gap // 2, (room - gap) // 2
        self.key(x, ky, kw, kh, self.t['cancel'], 'BUTTON', 'INK')
        self.key(x + kw + gap, ky, kw, kh, yes, 'ALERT' if danger else 'ACCENT', 'ON_ACCENT')
        return self

    def pick(self, title, options, chosen):
        px, w, gap, rh = self.px, self.w * 2 // 5, self.px(8), self.mm(8)
        tallest = max(px(480), self.h * 3 // 5) - 2 * px(22) - 2
        rows = min(7, (tallest - px(56) - 2 * gap - rh) // (rh + gap))
        n = min(rows, len(options)); more = len(options) > n
        x, y, room, key = self.popup(w, px(56) + 2 * gap + n * (rh + gap) + (rh if more else -gap))
        self.line(title, 'HEADLINE', 'INK', x, y, room - key - px(12), key)
        top, pad, ic = y + key + 2 * gap, px(14), self.lh('ICON_SMALL')
        for i, o in enumerate(options[:n]):
            on, ry = o == chosen, top + i * (rh + gap)
            self.block(x, ry, room, rh, 'ACCENT' if on else 'BUTTON')
            found = re.fullmatch(r'(.+) \[(.+?) · (secured|open) · (-\d+) dBm\]', o)
            if found:
                name, band, security, dbm = found.groups()
                bw, bg, tall = px(6), px(3), px(24); at = x + room - pad - 4 * bw - 3 * bg
                ink, soft = ('ON_ACCENT', 'ON_ACCENT') if on else ('INK', 'MUTED')
                lit = sum(int(dbm) >= v for v in (-999, -75, -67, -55))
                ground, full = (ImageColor.getrgb(self.look[c]) for c in ('ACCENT' if on else 'BUTTON', ink))
                faint = tuple((4 * a + b) // 5 for a, b in zip(ground, full))
                for k in range(4):
                    bh = tall * (k + 1) // 4
                    self.block(at + k * (bw + bg), ry + (rh + tall) // 2 - bh, bw, bh, ink if k < lit else faint, px(2))
                at -= gap + ic
                if security == 'secured': self.icon('lock', soft, at, ry, ic, rh)
                band_w = self.tw('2.4 GHz', 'BODY') + 2; at -= gap + band_w
                self.line(band.replace('.', self.t['decimal']), 'BODY', soft, at, ry, band_w, rh, 'r')
                self.line(name, 'BODY_LARGE', ink, x + pad, ry, at - gap - x - pad, rh)
                continue
            self.line(o, 'BODY_LARGE', 'ON_ACCENT' if on else 'INK', x + pad, ry, room - 3 * pad - ic, rh)
            if on: self.icon('check', 'ON_ACCENT', x + room - pad - ic, ry, ic, rh)
        if more:
            ry, side = top + n * (rh + gap), self.mm(16)
            self.key(x, ry, side, rh, chr(ICONS['left']), 'BUTTON', 'OFF', f='ICON_SMALL')
            self.key(x + room - side, ry, side, rh, chr(ICONS['right']), 'BUTTON', 'INK', f='ICON_SMALL')
            self.line(f'1 / {-(-len(options) // n)}', 'BODY_LARGE', 'MUTED', x, ry, room, rh, 'm')
        return self

    # ---- the keyboard's card
    def keyboard(self, typed):
        px, m = self.px, min(16, self.px(16))
        key = px(56)
        self.block(m, m, key, key, 'KEY', key // 2); self.icon('back', 'INK', m, m, key, key)
        self.line(self.t['password_title'], 'HEADLINE', 'INK', key, m, self.w - 2 * key, key, 'm')
        top, cw, ch = m + key + px(12), self.w - 2 * m, self.h - 2 * m - key - px(12)
        width = min(cw, self.mm(190)); left = m + (cw - width) // 2
        gap, nh = px(8), self.lh('BODY')
        kh, kw = min((ch - nh - 7 * gap) // 6, self.mm(13)), (width - 9 * gap) // 10
        cap = lambda x, y, w, s, g='CARD', i='INK', f='BODY_LARGE': self.key(x, y, w, kh, s, g, i, f=f)
        done = 2 * kw + gap; fw = width - done - kw - 2 * gap; pad = px(14)
        self.block(left, top, fw, kh, 'CARD')
        self.line('•' * len(typed), 'BODY_LARGE', 'INK', left + pad, top, fw - 2 * pad, kh)
        cap(left + fw + gap, top, kw, chr(ICONS['eye']), 'KEY', f='ICON_SMALL')
        cap(left + width - done, top, done, self.t['take_over'], 'ACCENT', 'ON_ACCENT')
        self.line(self.t['password_length'].replace('{n}', str(len(typed))), 'BODY', 'MUTED', left + pad, top + kh + gap // 2, width - 2 * pad, nh)
        y = top + kh + nh + 2 * gap
        for r, row in enumerate(['1234567890'] + self.t['keyboard'].split()):
            x = left + (width - len(row) * kw - (len(row) - 1) * gap) // 2
            if r == 3:
                side = x - left - gap
                cap(left, y, side, chr(ICONS['shift']), 'KEY', f='ICON_SMALL')
                cap(left + width - side, y, side, chr(ICONS['erase']), 'KEY', f='ICON_SMALL')
            for c in row: cap(x, y, kw, c); x += kw + gap
            y += kh + gap
        cap(left, y, done, '#+=', 'KEY')
        sw = width - done - 3 * kw - 4 * gap
        cap(left + done + gap, y, sw, self.t['space'])
        for i, c in enumerate('.-_'): cap(left + done + sw + 2 * gap + i * (kw + gap), y, kw, c)
        return self

    def done(self): return self.image.resize((self.w, self.h), Image.LANCZOS)


# The rows of components/rutx50/rutx50.cpp: kind, entity option, label, section, icon.
TILES = {
    'connection': [('value', 'uplink', 'uplink', 0), ('value', 'internet', 'internet', 0), ('value', 'wifi_name', 'wifi_name', 0),
                   ('value', 'wifi_signal', 'wifi_signal', 0), ('value', 'portal', 'portal', 0),
                   ('value', 'over_wifi', 'over_wifi', 0), ('value', 'over_mobile', 'over_mobile', 0), ('value', 'clients', 'clients', 0),
                   ('select', 'priority', 'priority', 0), ('press', 'start', 'portal_start', 0, 'login')],
    'wifi': [('heading', '', 'new_network', 0), ('press', 'scan', 'scan', 0, 'wifi'), ('select', 'found', 'found', 0),
             ('password', 'password', 'password', 0), ('press', 'add', 'add', 0, 'plus'), ('note', 'result', 'result', 0),
             ('heading', '', 'saved_networks', 1), ('select', 'saved', 'saved', 1), ('press', 'connect', 'connect', 1, 'connect'),
             ('press', 'remove', 'remove', 1, 'trash')],
    'mobile': [('heading', '', 'reception', 0), ('value', 'operator', 'operator', 0), ('value', 'network', 'network', 0), ('value', 'band', 'band', 0),
               ('value', 'rsrp', 'rsrp', 0), ('value', 'sinr', 'sinr', 0), ('select', 'sim', 'sim', 0),
               ('heading', '', 'usage', 1), ('value', 'today', 'today', 1), ('value', 'month', 'month', 1),
               ('value', 'limit', 'limit', 1), ('value', 'abroad', 'abroad', 1),
               ('switch', 'roaming1', 'roaming1', 1), ('switch', 'roaming2', 'roaming2', 1)],
    'access': [('switch', 'http', 'http', 0), ('switch', 'https', 'https', 0), ('switch', 'ssh', 'ssh', 0),
               ('press', 'restart', 'restart', 0, 'restart')],
}


def states(lang):
    t = json.loads((HERE / f'translations/{lang}.json').read_text(encoding='utf-8'))['screen']
    dec = t['decimal']
    kept = t['msg_found'].replace('{n}', '9').replace('{seen}', '14').replace('{saved}', '2')
    return dict(uplink=(t['state_wifi'], None), internet=(t['online'], 'GOOD'), wifi_name=('Camping Ostsee', None),
                wifi_signal=('-61 dBm', 'GOOD'), portal=(t['state_idle'], None), priority=(t['state_wifi_first'], None),
                found=('Camping Ostsee · 5 GHz', None), over_wifi=(t['online'], 'GOOD'), over_mobile=(t['online'], 'GOOD'),
                clients=('7', None), operator=('Telekom.de', None), limit=(f'42{dec}6 %', 'GOOD'), abroad=(t['no'], None), password=(t['password_set'], None), result=(kept, None),
                saved=('Camping Ostsee', None), network=('5G NSA', None), band=('B3 + N78', None), rsrp=('-93 dBm', 'GOOD'),
                sinr=('11 dB', 'BUSY'), sim=('SIM 1', None), today=(f'1{dec}84 GB', None), month=(f'42{dec}6 GB', None),
                roaming1=(t['on'], 'BUSY'), roaming2=(t['off'], None), http=(t['off'], None), https=(t['off'], None),
                ssh=(t['off'], None))


WIFI_PAGE = [('connection', 0, 0, 2, 5), ('wifi', 2, 0, 3, 5)]
MOBILE_PAGE = [('mobile', 0, 0, 3, 5), ('access', 3, 0, 2, 5)]


def main():
    out = HERE / 'docs'; out.mkdir(exist_ok=True)
    crow = lambda look=LIGHT: Screen(1024, 600, 117, look, 'de')
    de, en = states('de'), states('en')
    networks = yaml.safe_load((HERE / 'preview.yaml').read_text(encoding='utf-8'))['states']['select.router_rutx50_gefundene_wlans']['attributes']['options']
    t = crow().t
    crow().page(WIFI_PAGE, de).done().save(out / 'wlan.png')
    crow(DARK).page(MOBILE_PAGE, de).done().save(out / 'mobilfunk.png')
    crow().page(WIFI_PAGE, de).pick(t['found'], networks, networks[0]).done().save(out / 'netz-waehlen.png')
    crow(DARK).page(MOBILE_PAGE, de).ask(t['turn_on'].replace('{name}', t['http']), t['access_question'], t['yes_on'], True).done().save(out / 'rueckfrage.png')
    crow().keyboard('campingplatz').done().save(out / 'tastatur.png')

    sys.path.insert(0, str(PLUGINS / 'tools'))
    os.environ['TESSERA_TREE'] = str(TESSERA)
    import store_image as si
    app = json.loads((HERE / 'translations/en.json').read_text(encoding='utf-8'))['app']
    large = Screen(1280, 800, 150, LIGHT, 'en').page(WIFI_PAGE, en).done().resize((2560, 1600), Image.LANCZOS)
    small = Screen(480, 480, 170, DARK, 'en').page([('mobile', 0, 0, 2, 3)], en, 2, 3).done().resize((960, 960), Image.LANCZOS)
    tiny = Screen(320, 240, 120, LIGHT, 'en').page([('access', 0, 0, 3, 3)], en, 3, 3).done().resize((640, 480), Image.LANCZOS)
    si.save(si.picture(large, small, tiny, None, None, app['name'], app['summary']), HERE / 'store.png')


main()
