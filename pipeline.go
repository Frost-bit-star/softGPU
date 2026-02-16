package main

// ------------------ Pipeline ------------------
// A minimal pipeline holds a CPU fragment shader function
type Pipeline struct {
	FragmentShader func(x, y int, w, h int, args interface{}) uint32
}

// LoadPipeline returns a pipeline by name.
// For now, we return a default pipeline with no shader.
func LoadPipeline(name string) *Pipeline {
	// Example: you can add named shaders here later
	// e.g. "gradient", "checker", etc.
	return &Pipeline{
		FragmentShader: nil,
	}
}

// UpdateSceneForFrame is optional per-frame logic.
// Currently a no-op for static scenes.
func UpdateSceneForFrame(cb *CommandBuffer, frame, total int) {
	// Placeholder: modify shapes/colors per frame if needed
}

