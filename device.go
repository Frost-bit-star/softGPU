package main

// ------------------ Framebuffer ------------------
type Framebuffer struct {
	Color  []uint32
	Depth  []float32
	Width  int
	Height int
}

func NewFramebuffer(w, h int) *Framebuffer {
	return &Framebuffer{
		Color:  make([]uint32, w*h),
		Depth:  make([]float32, w*h),
		Width:  w,
		Height: h,
	}
}

func (fb *Framebuffer) Clear(col uint32) {
	for i := range fb.Color {
		fb.Color[i] = col
	}
	for i := range fb.Depth {
		fb.Depth[i] = 1.0
	}
}

// ------------------ Device ------------------
type Device struct {
	Framebuffer     *Framebuffer
	Pipelines       []*Pipeline
	CurrentPipeline *Pipeline
}

func NewDevice(w, h int) *Device {
	return &Device{
		Framebuffer: NewFramebuffer(w, h),
		Pipelines:   []*Pipeline{},
	}
}

// ------------------ Rasterize ------------------
// Removed old tile-based rasterization; now a no-op
func (d *Device) Rasterize() {
	// No-op; all drawing handled by CommandBuffer.Execute()
}

// ------------------ Draw Primitives ------------------
func (d *Device) DrawRect(x, y, w, h int, col uint32) {
	for yy := y; yy < y+h; yy++ {
		for xx := x; xx < x+w; xx++ {
			if xx >= 0 && xx < d.Framebuffer.Width && yy >= 0 && yy < d.Framebuffer.Height {
				d.Framebuffer.Color[yy*d.Framebuffer.Width+xx] = col
			}
		}
	}
}

func (d *Device) DrawLine(points [][2]int, col uint32) {
	for i := 0; i < len(points)-1; i++ {
		x0, y0 := points[i][0], points[i][1]
		x1, y1 := points[i+1][0], points[i+1][1]
		d.drawLineSegment(x0, y0, x1, y1, col)
	}
}

func (d *Device) DrawLineFloat(points [][2]float32, col uint32) {
	for i := 0; i < len(points)-1; i++ {
		x0, y0 := int(points[i][0]), int(points[i][1])
		x1, y1 := int(points[i+1][0]), int(points[i+1][1])
		d.drawLineSegment(x0, y0, x1, y1, col)
	}
}

func (d *Device) drawLineSegment(x0, y0, x1, y1 int, col uint32) {
	dx := abs(x1 - x0)
	dy := -abs(y1 - y0)
	sx, sy := -1, -1
	if x0 < x1 {
		sx = 1
	}
	if y0 < y1 {
		sy = 1
	}
	err := dx + dy
	for {
		if x0 >= 0 && x0 < d.Framebuffer.Width && y0 >= 0 && y0 < d.Framebuffer.Height {
			d.Framebuffer.Color[y0*d.Framebuffer.Width+x0] = col
		}
		if x0 == x1 && y0 == y1 {
			break
		}
		e2 := 2 * err
		if e2 >= dy {
			err += dy
			x0 += sx
		}
		if e2 <= dx {
			err += dx
			y0 += sy
		}
	}
}

// ------------------ Draw Polygon / Triangle ------------------
func (d *Device) DrawPolygon(points [][2]float32, col uint32) {
	if len(points) < 3 {
		return
	}
	minY, maxY := d.Framebuffer.Height-1, 0
	for _, p := range points {
		if int(p[1]) < minY {
			minY = int(p[1])
		}
		if int(p[1]) > maxY {
			maxY = int(p[1])
		}
	}
	if minY < 0 {
		minY = 0
	}
	if maxY >= d.Framebuffer.Height {
		maxY = d.Framebuffer.Height - 1
	}

	for y := minY; y <= maxY; y++ {
		var nodes []int
		j := len(points) - 1
		for i := 0; i < len(points); i++ {
			yi := int(points[i][1])
			yj := int(points[j][1])
			if (yi < y && yj >= y) || (yj < y && yi >= y) {
				x := int(points[i][0] + (float32(y-yi)/float32(yj-yi))*(points[j][0]-points[i][0]))
				nodes = append(nodes, x)
			}
			j = i
		}
		if len(nodes) < 2 {
			continue
		}
		for i := 0; i < len(nodes); i += 2 {
			xStart := nodes[i]
			xEnd := nodes[i+1]
			if xStart > xEnd {
				xStart, xEnd = xEnd, xStart
			}
			if xStart < 0 {
				xStart = 0
			}
			if xEnd >= d.Framebuffer.Width {
				xEnd = d.Framebuffer.Width - 1
			}
			for x := xStart; x <= xEnd; x++ {
				d.Framebuffer.Color[y*d.Framebuffer.Width+x] = col
			}
		}
	}
}

// ------------------ Draw Image ------------------
func (d *Device) DrawImage(img []uint32, w, h, x0, y0 int) {
	for y := 0; y < h; y++ {
		for x := 0; x < w; x++ {
			px := x0 + x
			py := y0 + y
			if px >= 0 && px < d.Framebuffer.Width && py >= 0 && py < d.Framebuffer.Height {
				d.Framebuffer.Color[py*d.Framebuffer.Width+px] = img[y*w+x]
			}
		}
	}
}

// ------------------ Draw Shader ------------------
func (d *Device) DrawShader(shader func(x, y int, w, h int, args interface{}) uint32, args interface{}) {
	w, h := d.Framebuffer.Width, d.Framebuffer.Height
	for y := 0; y < h; y++ {
		for x := 0; x < w; x++ {
			d.Framebuffer.Color[y*w+x] = shader(x, y, w, h, args)
		}
	}
}

// ------------------ Helpers ------------------
func abs(a int) int {
	if a < 0 {
		return -a
	}
	return a
}

