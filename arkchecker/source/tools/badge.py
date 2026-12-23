#!/usr/bin/env python3
"""Make works_on_ark5.png from works_on_ark4.png.

usage: badge.py works_on_ark4.png works_on_ark5.png

The background under the 4 is filled in from the pixels around it, the purple
half is turned orange, and a 5 is drawn with the stroke sizes of the other
letters.
"""
import sys

import numpy as np
from PIL import Image

# Edges in pixels, measured from the antialiasing in works_on_ark4.png.
LEFT, RIGHT = 376.28, 427.0
STUB_RIGHT, POST_LEFT = 383.55, 419.83
TOP, BOTTOM = 30.0, 54.89
MID_TOP, MID_BOTTOM = 40.4, 44.03
BAR = 3.155

FOUR = [
    (LEFT, TOP, STUB_RIGHT, MID_BOTTOM),
    (LEFT, MID_TOP, RIGHT, MID_BOTTOM),
    (POST_LEFT, TOP, RIGHT, BOTTOM),
]
FIVE = [
    (LEFT, TOP, RIGHT, TOP + BAR),
    (LEFT, TOP, STUB_RIGHT, MID_BOTTOM),
    (LEFT, MID_TOP, RIGHT, MID_BOTTOM),
    (POST_LEFT, MID_TOP, RIGHT, BOTTOM),
    (LEFT, BOTTOM - BAR, RIGHT, BOTTOM),
]


def coverage(shape, size):
    """Share of each pixel covered by a set of rectangles."""
    height, width = size
    scale = 20
    fine = np.zeros((height * scale, width * scale), bool)
    for x0, y0, x1, y1 in shape:
        x0, y0, x1, y1 = (round(v * scale) for v in (x0, y0, x1, y1))
        fine[y0:y1, x0:x1] = True
    return fine.reshape(height, scale, width, scale).mean((1, 3))


def fill(image, hole):
    """Smooth fill: every pixel in the hole becomes the mean of its neighbours."""
    out = image.copy()
    out[hole] = image[~hole & grow(hole, 3)].mean(0)
    for _ in range(4000):
        mean = (np.roll(out, 1, 0) + np.roll(out, -1, 0)
                + np.roll(out, 1, 1) + np.roll(out, -1, 1)) / 4
        out[hole] = mean[hole]
    return out


def grow(mask, steps):
    for _ in range(steps):
        mask = (mask | np.roll(mask, 1, 0) | np.roll(mask, -1, 0)
                | np.roll(mask, 1, 1) | np.roll(mask, -1, 1))
    return mask


def draw(background, shape):
    alpha = coverage(shape, background.shape[:2])[..., None]
    return np.rint(background * (1 - alpha) + 255 * alpha)


def orange(rgb, letters):
    """Gives the purple half orange colours of the same brightness order."""
    red, green, blue = (rgb[..., i] for i in range(3))
    purple = np.clip((red + blue - 2 * green) / 60, 0, 1)
    purple[:, :150] = 0
    light = rgb.max(2) / 255
    ramp = [0, 0.15, 0.35, 0.6, 0.8]
    new = np.stack([np.interp(light, ramp, c) for c in
                    ([22, 84, 176, 236, 255], [8, 28, 66, 118, 176], [4, 6, 8, 14, 44])], 2)
    weight = (np.maximum(purple, letters) * (np.arange(rgb.shape[1]) >= 150))[..., None]
    return rgb * (1 - weight) + new * weight


def main():
    source, target = sys.argv[1:3]
    pixels = np.array(Image.open(source).convert("RGBA"))
    rgb = pixels[..., :3].astype(float)
    background = fill(rgb, grow(coverage(FOUR, rgb.shape[:2]) > 0, 1))

    # Drawing the 4 again must give back the original badge.
    error = np.abs(draw(background, FOUR) - rgb).max(2)
    print("redrawn 4: worst pixel off by %d, %d pixels off by more than 8"
          % (error.max(), (error > 8).sum()))

    # Take the white word off, colour what is behind it, put the word back.
    word = np.zeros(rgb.shape[:2])
    word[25:62, 170:374] = np.clip((rgb[25:62, 170:374, 1] - 60) / 195, 0, 1)
    plain = fill(rgb, grow(word > 0.02, 1) | grow(coverage(FOUR, rgb.shape[:2]) > 0, 1))
    result = orange(plain, np.zeros(rgb.shape[:2]))
    result = result * (1 - word[..., None]) + 255 * word[..., None]
    pixels[..., :3] = draw(result, FIVE)
    Image.fromarray(pixels).save(target, optimize=True)


if __name__ == "__main__":
    main()
