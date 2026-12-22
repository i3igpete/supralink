"""Refresh dashboard masks and backplates from the checked-in icons and Arial Bold."""
import argparse
from hashlib import sha256
from pathlib import Path
from shutil import copyfile
from tempfile import TemporaryDirectory

from PIL import Image, ImageDraw, ImageFont
import g_meter_art
import ignition_art
import intake_fuel_art
import oil_cooling_art
import resources
from topic_art import ART

ROOT = ART.parents[2]
BOLD_SHA256 = "4d59199834e7439c67ea4949407639961060b21b173833f566eb60ac6fd8f5af"


def captions(font):
    titles = ("Home", "Oil & Cooling", "Intake & Fuel", "Cylinder Ignition Angles", "G Meter")
    title_face = ImageFont.truetype(font, 18)
    count_face = ImageFont.truetype(font, 16)
    # Keep both sets of original navigation tiles, including the optional sixth.
    for count, stem in ((5, "footer"), (6, "footer6")):
        for page, title in enumerate(titles):
            path = ART / f"{stem}-{page}.png"
            footer = Image.open(path).convert("RGBA")
            draw = ImageDraw.Draw(footer)
            ground = footer.getpixel((300, 24))
            draw.rectangle((0, 3, 290, 43), fill=ground)
            draw.rectangle((1040, 3, 1171, 43), fill=ground)
            draw.text((6, 31), title, font=title_face, fill="#d2e8f8", anchor="ls")
            draw.text((1164, 30), f"{page+1} / {count}", font=count_face, fill="#b7cad9", anchor="rs")
            footer.save(path)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--fonts", type=Path, required=True)
    args = parser.parse_args()
    font = args.fonts / "arialbd.ttf"
    if sha256(font.read_bytes()).hexdigest() != BOLD_SHA256:
        parser.error("Expected the Arial Bold input documented in README.md")
    for art in (oil_cooling_art, ignition_art, g_meter_art):
        art.draw(args.fonts)
    intake_fuel_art.build(str(font), str(font))
    captions(str(font))
    with TemporaryDirectory() as tmp:
        out = Path(tmp) / "SupraLink"
        resources.build(out, str(font), str(font))
        for atlas in ("readout_atlas.inc", "topic_atlas.inc"):
            copyfile(out.parent / atlas, ROOT / "assets/generated" / atlas)
        images = "SupraLink_ALL_Images.zip"
        copyfile(out / images, ROOT / "installer/payload/SupraLink" / images)


if __name__ == "__main__":
    main()
