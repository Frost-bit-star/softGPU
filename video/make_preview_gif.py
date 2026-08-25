#!/usr/bin/env python3
"""Generate a small preview GIF from rendered PNG frames."""
import glob
import os
from PIL import Image

FRAMES_DIR = "video/frames"
OUTPUT = "video/preview.gif"
TARGET_WIDTH = 480
FPS = 8

def main():
    frames = sorted(glob.glob(os.path.join(FRAMES_DIR, "*.png")))
    if not frames:
        print("No frames found!")
        return

    imgs = []
    for f in frames:
        img = Image.open(f).convert("RGB")
        img = img.resize((TARGET_WIDTH, int(img.height * TARGET_WIDTH / img.width)), Image.NEAREST)
        for _ in range(FPS):
            imgs.append(img)

    for _ in range(FPS * 2):
        imgs.append(imgs[-1])

    imgs[0].save(
        OUTPUT,
        save_all=True,
        append_images=imgs[1:],
        duration=1000 // FPS,
        loop=0,
        optimize=True,
    )
    size = os.path.getsize(OUTPUT)
    print(f"Written {OUTPUT}: {size / 1024:.0f}KB, {len(imgs)} frames")

if __name__ == "__main__":
    main()
