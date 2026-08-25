#!/usr/bin/env python3
"""Assemble rendered PNG frames into an AVI video using motion-JPEG."""
import struct
import os
import glob
import io
from PIL import Image

FPS = 24
SECONDS_PER_SLIDE = [4, 4, 5, 4, 4, 5, 4, 5, 5, 3]
FRAMES_DIR = "video/frames"
OUTPUT = "softgpu_explainer.avi"
SCALE = 2

def make_avi(frames, fps, outpath):
    images = []
    for img_path in frames:
        img = Image.open(img_path).convert("RGB")
        if SCALE != 1:
            img = img.resize((img.width // SCALE, img.height // SCALE), Image.NEAREST)
        images.append(img)

    width, height = images[0].size
    frame_size = width * height * 3

    # Encode each frame as JPEG for massive size reduction
    jpeg_frames = []
    for img in images:
        buf = io.BytesIO()
        img.save(buf, format='JPEG', quality=85)
        jpeg_frames.append(buf.getvalue())

    # Build RIFF AVI with mjpeg
    def chunk(tag, data):
        padded = data + b'\x00' * ((4 - len(data) % 4) % 4)
        return tag + struct.pack('<I', len(data)) + padded

    def list4(tag, inner):
        return b'LIST' + struct.pack('<I', 4 + len(inner)) + tag + inner

    usec = int(1000000 / fps)
    nframes = len(jpeg_frames)

    # avih
    avih_data = struct.pack('<IIIIIIIIIIII',
        usec, 0, 0, 0, nframes, 0,
        width, height, 0, 0, 0, 0)
    avih = chunk(b'avih', avih_data)

    # strh (AVIStreamHeader for MJPG)
    strh_data  = b'vids' + b'MJPG'                         # fccType + fccHandler (8)
    strh_data += struct.pack('<HH', 0, 0)                   # wPriority + wLanguage (4)
    strh_data += struct.pack('<II', usec, 1000000)           # dwScale + dwRate (8)
    strh_data += struct.pack('<II', 0, nframes)              # dwStart + dwLength (8)
    strh_data += struct.pack('<I', 0)                        # dwSuggestedBufferSize (4)
    strh_data += struct.pack('<i', -1)                       # dwQuality (4)
    strh_data += struct.pack('<I', 0)                        # dwSampleSize (4)
    strh_data += struct.pack('<hhhh', 0, 0, width, height)   # rcFrame (8)
    strh = chunk(b'strh', strh_data)

    # strf (BITMAPINFOHEADER for MJPG)
    strf_data = struct.pack('<IiiHHIIiiII',
        40, width, height, 1, 24, b'MJPG'[0] | (b'MJPG'[1]<<8) | (b'MJPG'[2]<<16) | (b'MJPG'[3]<<24), 0, 0, 0, 0, 0)
    strf = chunk(b'strf', strf_data)

    strl = list4(b'strl', strh + strf)
    hdrl = list4(b'hdrl', avih + strl)

    # movi list
    movi_inner = b''
    for jf in jpeg_frames:
        movi_inner += chunk(b'00dc', jf)

    movi = list4(b'movi', movi_inner)

    # idx1
    idx1 = b''
    offset = 0
    for jf in jpeg_frames:
        idx1 += struct.pack('<4sIII', b'00dc', 0x10, offset, len(jf))
        offset += 8 + len(jf) + ((4 - len(jf) % 4) % 4)
    idx1_chunk = chunk(b'idx1', idx1)

    avi_content = hdrl + movi + idx1_chunk
    riff = b'RIFF' + struct.pack('<I', 4 + len(avi_content)) + b'AVI ' + avi_content

    with open(outpath, 'wb') as f:
        f.write(riff)
    fsize = os.path.getsize(outpath)
    print(f"Written {outpath}: {nframes} frames, {width}x{height}, {fps}fps, {fsize/(1024*1024):.1f}MB")

def main():
    frames = sorted(glob.glob(os.path.join(FRAMES_DIR, "*.png")))
    if not frames:
        print("No frames found!")
        return

    print(f"Found {len(frames)} scene frames")

    expanded = []
    for i, fp in enumerate(frames):
        secs = SECONDS_PER_SLIDE[i] if i < len(SECONDS_PER_SLIDE) else 3
        for _ in range(secs * FPS):
            expanded.append(fp)

    print(f"Total video frames: {len(expanded)} ({len(expanded)/FPS:.1f}s)")
    make_avi(expanded, FPS, OUTPUT)

if __name__ == "__main__":
    main()
