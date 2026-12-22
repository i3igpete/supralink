"""Lay out captions once in RHMI coordinates, rasterize at both display sizes."""
from PIL import Image, ImageDraw, ImageFont


class Captions:
    def __init__(self, image):
        self.image = image
        self.runs = []

    def text(self, xy, text, *, font, fill, anchor, limit=None):
        self.runs.append((xy, text, font, fill, anchor, limit))

    def save(self, path):
        for size, name in [((1280, 430), 'panel-' + path.name), (self.image.size, path.name)]:
            image = self.image.resize(size, Image.Resampling.LANCZOS)
            draw = ImageDraw.Draw(image)
            sx, sy = size[0]/1172, size[1]/400
            for (x,y), text, face, color, anchor, limit in self.runs:
                n = round(face.size*sy)
                font = ImageFont.truetype(face.path, n)
                while limit and font.getlength(text) > limit*sx:
                    n -= 1
                    font = ImageFont.truetype(face.path, n)
                draw.text((round(x*sx),round(y*sy)), text, font=font, fill=color, anchor=anchor)
            image.save(path.with_name(name))
