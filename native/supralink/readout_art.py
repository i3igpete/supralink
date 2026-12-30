"""Create a compact alpha mask for each glyph in the dashboard fonts."""
from pathlib import Path
from bold_art import export

WHITE, CAPTION = "#FAFAFA", "#D2E8F8"
BLUE, GREEN, AMBER, RED = "#00A9FA", "#00F53A", "#FFC51B", "#FF393E"
# (x, y, width, height, alignment, font index)
LAYOUT = [(64,140,266,73,1,0),(267,42,126,40,2,1)]
def overview_readout(slot):
    return (480,50+94*slot,214,56,1,6)

LAYOUT += [overview_readout(i) for i in (0,2,3)]
LAYOUT += [(789,24+56*i,150,44,0,3) for i in range(3)]
for wheel in range(4):
    right=wheel%2
    x=1000 if right else 714
    y=215+103*(wheel//2)
    LAYOUT.extend([(x,y,158,37,2*right,4),(x,y+37,158,32,2*right,5)])
LAYOUT.append((416,27,56,22,1,7))  # Red brake percentage.
LAYOUT.append(overview_readout(1))  # Oil pressure below AFR.
LAYOUT.append((416,359,56,22,1,7))  # Blue accelerator percentage.
CAPTION_FACE = 7
LAYOUT.append((818,191,112,22,2,CAPTION_FACE))  # Pressure context beside FRONT LEFT.
# Cap height, unit size, maximum width, baseline and numeral aspect (percent).
FACES = [(44,0,140,60,114), (20,0,84,30,108), (0,0,0,0,0),
         (23,24,150,33,110), (20,21,158,30,112), (17,19,158,26,112),
         (31,29,194,45,116), (9,12,56,17,108)]


def export_atlas(dest, bold, regular):
    with Path(dest).open("w", encoding="ascii", newline="\n") as f:
        f.write("static const Row rows[]={"+",".join("{%d,%d,%d,%d}"%(w,h,a,s) for x,y,w,h,a,s in LAYOUT)+"};\n")
        f.write("static const Face faces[]={"+",".join("{%d,%d,%d,%d,%d}"%face for face in FACES)+"};\n")
        export(f, bold, regular)
