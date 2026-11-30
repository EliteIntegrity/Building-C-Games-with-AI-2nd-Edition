# Makes the pictures' copies for the browser, from Chapter 24, as
# docs/WEB.md says: one copy of every picture in assets/pictures, smaller, in
# a form every browser decodes itself, named as its picture is.
#
#     python tests/MakeWebPictures.py <assets/pictures> <assets/web/pictures>
#
# Every copy is a WebP, as lossy as the paintings allow, at half its
# picture's width and height, but the title's and the caves', which fill the
# screen, at the game's own 1280 by 720. A picture cut out of its background
# has transparent pixels, so its copy keeps an alpha channel, and a picture
# painted to its edges has none, so its copy has none either. It writes
# every copy into the copies' folder, making it first, and takes out
# anything else there, so the folder holds a copy of each picture and
# nothing more. Run again on the same pictures, with the same Pillow, it
# makes the same copies, byte for byte, which the check named web_pictures,
# tests/CheckWebPictures.cmake, holds the committed copies to. It needs
# Python 3 with Pillow, which reads PNG and writes WebP, and nothing else.
import pathlib
import sys

try:
    from PIL import Image, features
except ImportError:
    sys.exit("MakeWebPictures.py needs Pillow, Python's library for "
             "pictures, which this Python hasn't got")

# The game's own size, which the pictures that fill the screen are made at
SCREEN = (1280, 720)

# How closely each copy keeps its picture: WebP's quality, of 100, for the
# colors and for the alpha channel, and how hard the encoder looks, of 6
QUALITY = 86
ALPHA_QUALITY = 100
METHOD = 6


def copy_size(name, picture):
    """The size of a picture's copy: half its own, or the screen's."""
    if name == "title" or name.startswith("caves/"):
        return SCREEN
    return (picture.width // 2, picture.height // 2)


def transparent(picture):
    """Whether any of a picture's pixels is less than fully opaque."""
    if picture.mode not in ("RGBA", "LA", "PA") and \
            "transparency" not in picture.info:
        return False
    return picture.convert("RGBA").getchannel("A").getextrema()[0] < 255


def make_copy(source, target, name):
    """Makes the copy of the picture in source, as target, a WebP."""
    with Image.open(source) as picture:
        picture.load()
        clear = transparent(picture)
        picture = picture.convert("RGBA" if clear else "RGB")
        copy = picture.resize(copy_size(name, picture),
                              Image.Resampling.LANCZOS)
    target.parent.mkdir(parents=True, exist_ok=True)
    copy.save(target, "WEBP", quality=QUALITY, alpha_quality=ALPHA_QUALITY,
              method=METHOD)


def main():
    if len(sys.argv) != 3:
        sys.exit("Say where the pictures are and where their copies go: "
                 "python MakeWebPictures.py <pictures> <copies>")
    if not features.check("webp"):
        sys.exit("This Pillow can't write WebP")
    pictures = pathlib.Path(sys.argv[1])
    copies = pathlib.Path(sys.argv[2])
    sources = sorted(pictures.rglob("*.png"))
    if not sources:
        sys.exit(f"{pictures} has no pictures to copy")

    made = set()
    for source in sources:
        name = source.relative_to(pictures).with_suffix("").as_posix()
        target = copies / (name + ".webp")
        make_copy(source, target, name)
        made.add(target.resolve())

    # Anything else in the copies' folder isn't a copy of a picture
    for present in sorted(copies.rglob("*"), reverse=True):
        if present.is_file() and present.resolve() not in made:
            present.unlink()
        elif present.is_dir() and not any(present.iterdir()):
            present.rmdir()
    total = sum(path.stat().st_size for path in made)
    print(f"Made {len(made)} copies in {copies}, {total} bytes in all")


if __name__ == "__main__":
    main()
