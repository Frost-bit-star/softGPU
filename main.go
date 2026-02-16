package main

import (
	"encoding/json"
	"flag"
	"fmt"
	"image"
	"image/color"
	"image/png"
	"os"
	"os/exec"
	"path/filepath"
	"runtime"
)

// ------------------ Scene JSON Structs ------------------
type Scene struct {
	Width    int       `json:"width"`
	Height   int       `json:"height"`
	Pipeline string    `json:"pipeline"`
	Frames   int       `json:"frames"`
	Commands []Command `json:"commands"`
}

// ------------------ Main ------------------
func main() {
	scenePath := flag.String("scene", "scene.json", "Path to scene JSON")
	outFile := flag.String("out", "out.png", "Output file or prefix")
	mode := flag.String("mode", "image", "image | sequence | video")
	fps := flag.Int("fps", 30, "FPS for video mode")
	flag.Parse()

	data, err := os.ReadFile(*scenePath)
	if err != nil {
		fmt.Println("Failed to read scene:", err)
		os.Exit(1)
	}

	var scene Scene
	if err := json.Unmarshal(data, &scene); err != nil {
		fmt.Println("Failed to parse JSON:", err)
		os.Exit(1)
	}

	if scene.Frames <= 0 {
		scene.Frames = 1
	}

	runtime.GOMAXPROCS(runtime.NumCPU())

	dev := NewDevice(scene.Width, scene.Height)

	// Fill background to test rendering
	dev.Framebuffer.Clear(0xFFFFFFFF) // white background
	// Optional: test rectangle to confirm framebuffer works
	dev.DrawRect(50, 50, 200, 100, 0xFFFF0000) // red rectangle

	// Load pipeline (procedural shader or default)
	pipeline := LoadPipeline(scene.Pipeline)
	dev.Pipelines = append(dev.Pipelines, pipeline)
	dev.CurrentPipeline = pipeline

	// Build command buffer from JSON
	cb := NewCommandBuffer()
	for _, cmd := range scene.Commands {
		cb.Add(cmd)
	}

	// Dispatch based on mode
	switch *mode {
	case "image":
		renderImage(dev, cb, *outFile)
	case "sequence":
		renderSequence(dev, cb, *outFile, scene.Frames)
	case "video":
		renderVideo(dev, cb, *outFile, scene.Frames, *fps)
	default:
		fmt.Println("Invalid mode")
	}
}

// ------------------ Render Helpers ------------------
func renderImage(dev *Device, cb *CommandBuffer, out string) {
	cb.Execute(dev, 0)
	WritePNG(out, dev.Framebuffer.Color, dev.Framebuffer.Width, dev.Framebuffer.Height)
	fmt.Println("Image rendered ->", out)
}

func renderSequence(dev *Device, cb *CommandBuffer, out string, frames int) {
	ext := filepath.Ext(out)
	base := out[:len(out)-len(ext)]
	for i := 0; i < frames; i++ {
		UpdateSceneForFrame(cb, i, frames) // optional per-frame updates
		cb.Execute(dev, i)
		filename := fmt.Sprintf("%s_%03d%s", base, i, ext)
		WritePNG(filename, dev.Framebuffer.Color, dev.Framebuffer.Width, dev.Framebuffer.Height)
		fmt.Printf("Rendered frame %d/%d -> %s\n", i+1, frames, filename)
	}
}

func renderVideo(dev *Device, cb *CommandBuffer, out string, frames int, fps int) {
	renderSequence(dev, cb, "frame.png", frames)
	cmd := exec.Command("ffmpeg",
		"-y",
		"-framerate", fmt.Sprintf("%d", fps),
		"-i", "frame_%03d.png",
		"-c:v", "libx264",
		"-pix_fmt", "yuv420p",
		out,
	)
	cmd.Stdout = os.Stdout
	cmd.Stderr = os.Stderr
	if err := cmd.Run(); err != nil {
		fmt.Println("FFmpeg failed:", err)
		os.Exit(1)
	}
	fmt.Println("Video created ->", out)
}

// ------------------ PNG Writer ------------------
func WritePNG(filename string, buf []uint32, w, h int) {
	img := image.NewRGBA(image.Rect(0, 0, w, h))
	for y := 0; y < h; y++ {
		for x := 0; x < w; x++ {
			c := buf[y*w+x]
			a := uint8((c >> 24) & 0xFF)
			r := uint8((c >> 16) & 0xFF)
			g := uint8((c >> 8) & 0xFF)
			b := uint8(c & 0xFF)
			img.SetRGBA(x, y, color.RGBA{r, g, b, a})
		}
	}
	f, err := os.Create(filename)
	if err != nil {
		panic(err)
	}
	defer f.Close()
	png.Encode(f, img)
}

