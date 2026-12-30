"""Original dashboard strokes, in hundredths of cap height. Build time only."""
import re
from PIL import Image, ImageDraw, ImageFont

PATHS = {
'0':'M20 8 H80 Q93 8 93 22 V78 Q93 92 80 92 H20 Q7 92 7 78 V22 Q7 8 20 8Z',
'1':'M22 8 H48 Q61 8 61 22 V100',
'2':'M7 24 V21 Q7 8 20 8 H80 Q93 8 93 21 V29 Q93 38 82 41 L18 58 Q7 61 7 72 V92 H99',
'3':'M1 8 H79 Q92 8 92 21 V36 Q92 50 79 50 H23 M77 50 Q93 50 93 64 V79 Q93 92 80 92 H1',
'4':'M53 5 L10 48 Q1 58 13 58 H97 M92 0 V100',
'5':'M99 8 H7 V34 Q7 47 20 47 H80 Q93 47 93 60 V79 Q93 92 80 92 H1',
'6':'M98 8 H20 Q7 8 7 22 V78 Q7 92 20 92 H80 Q93 92 93 78 V61 Q93 47 80 47 H7',
'7':'M1 8 H86 Q98 8 89 18 L22 96',
'8':'M21 50 Q8 50 8 37 V21 Q8 8 21 8 H79 Q92 8 92 21 V37 Q92 50 79 50 Z M21 50 Q7 50 7 63 V79 Q7 92 21 92 H79 Q93 92 93 79 V63 Q93 50 79 50',
'9':'M2 92 H80 Q93 92 93 78 V22 Q93 8 80 8 H20 Q7 8 7 22 V39 Q7 53 20 53 H93',
'-':'M0 53 H70','+':'M0 53 H70 M35 18 V88', '~':'M8 92 L52 9 L96 92Z'
}
DIGITAL = '0123456789-+~.,^ '
ADVANCE = {'.':23, ',':25, '+':70, '-':70, '^':45, ' ':18, '~':105}
LABELS = '0123456789-+.,^% ABCDEFGHIKLMNOPQRSTUVWYabcdefghijklmnopqrstuvwxyz/:()?&#'


def strokes(path):
    """Flatten the quadratic segments. Open contours have butt caps."""
    tokens = iter(re.findall(r'[A-Z]|[0-9]+', path))
    points = []
    for op in tokens:
        if op == 'M':
            if points:
                yield points
            points = [(int(next(tokens)), int(next(tokens)))]
        elif op == 'Z':
            points.append(points[0])
        elif op == 'Q':
            x, y = points[-1]
            a, b, c, d = (int(next(tokens)) for _ in range(4))
            for i in range(1, 17):
                t = i / 16
                u = 1 - t
                points.append((u*u*x + 2*t*u*a + t*t*c, u*u*y + 2*t*u*b + t*t*d))
        else:
            x, y = points[-1]
            points.append((x if op == 'V' else int(next(tokens)),
                           y if op == 'H' else int(next(tokens))))
    yield points


def numeral(ch, weight):
    scale = 6
    mask = Image.new('L', (scale * ADVANCE.get(ch, 100), scale * 112))
    draw = ImageDraw.Draw(mask)
    if ch in '.,':
        draw.rectangle((0, 76*scale, 23*scale-1, 100*scale-1), fill=255)
        if ch == ',':
            draw.rectangle((9*scale, 96*scale, 21*scale, 112*scale), fill=255)
    elif ch == '^':
        draw.ellipse((0, 0, 44*scale, 40*scale), outline=255, width=13*scale)
    elif ch != ' ':
        for contour in strokes(PATHS[ch]):
            if ch.isdigit():
                contour = [(4.5+.91*x, 4+.92*y) for x,y in contour]
            points = [(round(x*scale), round(y*scale)) for x,y in contour]
            width = round(scale * weight * (.915 if ch.isdigit() else 1))
            draw.line(points, fill=255, width=width, joint='curve')
            if points[0] == points[-1]:
                x, y = points[0]
                r = width // 2
                draw.ellipse((x-r,y-r,x+r,y+r), fill=255)
    return mask


def export(f, bold, regular):
    from topic_art import array
    masks = bytearray()

    def table(name, rows):
        f.write(f'static const Glyph {name}[][{len(rows[0])}]={{\n')
        for row in rows:
            f.write('{' + ','.join('{%d,%d}' % entry for entry in row) + '},\n')
        f.write('};\n')

    def store(image):
        offset = len(masks)
        masks.extend(image.tobytes())
        return offset, image.width

    # Pre-filter at the actual destination heights. Fitting a narrow
    # field changes horizontal sampling only, never its baseline.
    numbers = []
    heights = list(range(8, 26)) + [27, 29, 31, 33, 39, 43, 44, 47]
    masters = {}
    for h in heights:
        row = []
        for ch in DIGITAL:
            weight = 23.8 if h >= 30 else 23 if h >= 17 else 21.8
            if (ch, weight) not in masters:
                masters[ch, weight] = numeral(ch, weight)
            width = max(1, round(h * 1.16 * ADVANCE.get(ch, 100) / 100))
            row.append(store(masters[ch, weight].resize(
                (width, h + round(h*.12)), Image.Resampling.LANCZOS)))
        numbers.append(row)
    f.write(f'static const char digits[]="{DIGITAL}", labels[]="{LABELS}";\n')
    f.write(array('advance', [ADVANCE.get(ch,100) for ch in DIGITAL]))
    f.write(array('heights', heights))
    table('numbers', numbers)
    letters = []
    for size in range(10, 33):
        font = ImageFont.truetype(bold, size * 4)
        row = []
        for ch in LABELS:
            glyph = '°' if ch == '^' else ch
            w = max(1, round(font.getlength(glyph) * 1.035 / 4))
            im = Image.new('L', (4*w, 5*size))
            ImageDraw.Draw(im).text((0, 4*size), glyph, font=font, fill=255, anchor='ls')
            row.append(store(im.resize((w, (5*size+2)//4), Image.Resampling.LANCZOS)))
        letters.append(row)
    table('letters', letters)
    # Standard uses the original Home point sizes and the same baseline
    # as the detail rows. Keep prefiltered masks for both output sizes.
    symbols = DIGITAL + 'FCPSI%bar'
    sizes = list(range(10, 34)) + [36, 44, 47, 56, 60]
    f.write(f'static const char standardSymbols[]="{symbols}";\n')
    f.write(array("standardSizes", sizes))
    standard = []
    # Only the tire temperature uses regular Arial.
    for size, path in [(s, bold) for s in sizes] + [(25, regular), (27, regular)]:
        font = ImageFont.truetype(path, size * 4)
        row = []
        for ch in symbols:
            glyph = {"^": "°", "~": "Δ"}.get(ch, ch)
            w = max(1, round(font.getlength(glyph) / 4))
            im = Image.new("L", (4*w, 5*size))
            ImageDraw.Draw(im).text((0, 4*size), glyph, font=font, fill=255, anchor="ls")
            row.append(store(im.resize((w, (5*size+2)//4), Image.Resampling.LANCZOS)))
        standard.append(row)
    table("standard", standard)
    f.write(array('masks', masks))
