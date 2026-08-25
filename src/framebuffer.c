#include "sg_framebuffer.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

SGFramebuffer *sg_framebuffer_create(int width, int height) {
    SGFramebuffer *fb = (SGFramebuffer *)calloc(1, sizeof(SGFramebuffer));
    fb->width  = width;
    fb->height = height;
    fb->color  = (uint32_t *)calloc(width * height, sizeof(uint32_t));
    fb->depth  = (float *)calloc(width * height, sizeof(float));
    return fb;
}

void sg_framebuffer_free(SGFramebuffer *fb) {
    if (!fb) return;
    free(fb->color);
    free(fb->depth);
    free(fb);
}

void sg_framebuffer_clear_color(SGFramebuffer *fb, uint32_t color) {
    int count = fb->width * fb->height;
    for (int i = 0; i < count; i++)
        fb->color[i] = color;
}

void sg_framebuffer_clear_depth(SGFramebuffer *fb) {
    int count = fb->width * fb->height;
    for (int i = 0; i < count; i++)
        fb->depth[i] = 1.0f;
}

void sg_framebuffer_clear(SGFramebuffer *fb, uint32_t color) {
    sg_framebuffer_clear_color(fb, color);
    sg_framebuffer_clear_depth(fb);
}

void sg_framebuffer_set_pixel(SGFramebuffer *fb, int x, int y, uint32_t color) {
    if (x >= 0 && x < fb->width && y >= 0 && y < fb->height)
        fb->color[y * fb->width + x] = color;
}

uint32_t sg_framebuffer_get_pixel(SGFramebuffer *fb, int x, int y) {
    if (x >= 0 && x < fb->width && y >= 0 && y < fb->height)
        return fb->color[y * fb->width + x];
    return 0;
}

static uint32_t crc_table[256];
static int crc_ready = 0;

static void crc_init(void) {
    if (crc_ready) return;
    for (uint32_t n = 0; n < 256; n++) {
        uint32_t c = n;
        for (int k = 0; k < 8; k++)
            c = (c & 1) ? (0xEDB88320u ^ (c >> 1)) : (c >> 1);
        crc_table[n] = c;
    }
    crc_ready = 1;
}

static uint32_t png_crc32(const unsigned char *data, int len) {
    uint32_t c = 0xFFFFFFFFu;
    for (int i = 0; i < len; i++)
        c = crc_table[(c ^ data[i]) & 0xFF] ^ (c >> 8);
    return c ^ 0xFFFFFFFFu;
}

static void put32be(unsigned char *b, uint32_t v) {
    b[0]=(v>>24)&0xFF; b[1]=(v>>16)&0xFF; b[2]=(v>>8)&0xFF; b[3]=v&0xFF;
}

static void write_chunk(FILE *fp, const char tag[4], const unsigned char *data, int len) {
    unsigned char hb[4];
    put32be(hb, (uint32_t)len);
    fwrite(hb, 1, 4, fp);
    fwrite(tag, 1, 4, fp);
    if (len > 0) fwrite(data, 1, len, fp);
    unsigned char *tmp = (unsigned char *)malloc(4 + len);
    memcpy(tmp, tag, 4);
    if (len > 0) memcpy(tmp + 4, data, len);
    uint32_t crc = png_crc32(tmp, 4 + len);
    free(tmp);
    unsigned char cb[4];
    put32be(cb, crc);
    fwrite(cb, 1, 4, fp);
}

int sg_png_write(const char *path, uint32_t *pixels, int w, int h) {
    crc_init();
    FILE *fp = fopen(path, "wb");
    if (!fp) return -1;

    unsigned char sig[8] = {137,80,78,71,13,10,26,10};
    fwrite(sig, 1, 8, fp);

    unsigned char ihdr[13];
    ihdr[0]=(w>>24)&0xFF; ihdr[1]=(w>>16)&0xFF; ihdr[2]=(w>>8)&0xFF; ihdr[3]=w&0xFF;
    ihdr[4]=(h>>24)&0xFF; ihdr[5]=(h>>16)&0xFF; ihdr[6]=(h>>8)&0xFF; ihdr[7]=h&0xFF;
    ihdr[8]=8; ihdr[9]=6; ihdr[10]=0; ihdr[11]=0; ihdr[12]=0;
    write_chunk(fp, "IHDR", ihdr, 13);

    int raw_size = h * (1 + w * 4);
    unsigned char *raw = (unsigned char *)malloc(raw_size);
    for (int y = 0; y < h; y++) {
        raw[y * (1 + w * 4)] = 0;
        for (int x = 0; x < w; x++) {
            uint32_t c = pixels[y * w + x];
            int off = y * (1 + w * 4) + 1 + x * 4;
            raw[off + 0] = (c >> 16) & 0xFF;
            raw[off + 1] = (c >> 8) & 0xFF;
            raw[off + 2] = c & 0xFF;
            raw[off + 3] = (c >> 24) & 0xFF;
        }
    }

    unsigned long s1 = 1, s2 = 0;
    for (int i = 0; i < raw_size; i++) {
        s1 = (s1 + raw[i]) % 65521;
        s2 = (s2 + s1) % 65521;
    }
    unsigned long adler = (s2 << 16) | s1;

    int max_blocks = (raw_size + 65534) / 65535;
    unsigned char *idat = (unsigned char *)malloc(raw_size + max_blocks * 5 + 10);
    int pos = 0;
    idat[pos++] = 0x08;
    idat[pos++] = 0x1D;
    int remaining = raw_size;
    int src = 0;
    while (remaining > 0) {
        int block = remaining > 65535 ? 65535 : remaining;
        int is_last = (remaining == block) ? 1 : 0;
        idat[pos++] = is_last ? 0x01 : 0x00;
        idat[pos++] = block & 0xFF;
        idat[pos++] = (block >> 8) & 0xFF;
        idat[pos++] = (~block) & 0xFF;
        idat[pos++] = ((~block) >> 8) & 0xFF;
        memcpy(idat + pos, raw + src, block);
        pos += block;
        src += block;
        remaining -= block;
    }
    idat[pos++] = (adler >> 24) & 0xFF;
    idat[pos++] = (adler >> 16) & 0xFF;
    idat[pos++] = (adler >> 8) & 0xFF;
    idat[pos++] = adler & 0xFF;

    write_chunk(fp, "IDAT", idat, pos);
    free(idat);

    unsigned char iend[1] = {0};
    write_chunk(fp, "IEND", iend, 0);

    free(raw);
    fclose(fp);
    return 0;
}
