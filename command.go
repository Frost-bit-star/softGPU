package main

// ------------------ Command Types ------------------
type CommandType int

const (
	CmdClear CommandType = iota
	CmdDraw      // any shape (rect, triangle, polygon, line)
	CmdImage     // image drawing
	CmdShader    // procedural shader
)

// ------------------ Generic Shape ------------------
type Shape struct {
	Type   string      `json:"type"`   // "triangle", "rect", "polygon", "line"
	Points [][2]float32 `json:"points"` // vertices for polygon/triangle/line
	Color  uint32      `json:"color"`  // optional solid color
}

// ------------------ Image Struct ------------------
type ImageData struct {
	Pixels []uint32
	Width  int
	Height int
}

// ------------------ Command Struct ------------------
type Command struct {
	Type       CommandType  `json:"type"`
	Shape      *Shape       `json:"shape,omitempty"`      // for CmdDraw
	ImageData  *ImageData   `json:"imageData,omitempty"`  // for CmdImage
	ShaderName string       `json:"shaderName,omitempty"` // for CmdShader
	ShaderArgs interface{}  `json:"shaderArgs,omitempty"` // JSON shader parameters
	ClearColor uint32       `json:"clearColor,omitempty"` // for CmdClear
}

// ------------------ Command Constructors ------------------
func NewCmdClear(color uint32) Command {
	return Command{Type: CmdClear, ClearColor: color}
}

func NewCmdDraw(shape Shape) Command {
	return Command{Type: CmdDraw, Shape: &shape}
}

func NewCmdImage(img *ImageData, x, y int) Command {
	// Wrap image in a Shape for position
	shape := Shape{
		Type:   "image",
		Points: [][2]float32{{float32(x), float32(y)}},
	}
	return Command{Type: CmdImage, ImageData: img, Shape: &shape}
}

func NewCmdShader(name string, args interface{}) Command {
	return Command{Type: CmdShader, ShaderName: name, ShaderArgs: args}
}

// ------------------ Command Buffer ------------------
type CommandBuffer struct {
	Commands []Command
}

func NewCommandBuffer() *CommandBuffer {
	return &CommandBuffer{Commands: []Command{}}
}

func (cb *CommandBuffer) Add(cmd Command) {
	cb.Commands = append(cb.Commands, cmd)
}

// ------------------ Execute Commands ------------------
func (cb *CommandBuffer) Execute(dev *Device, frame int) {
	for _, cmd := range cb.Commands {
		switch cmd.Type {

		case CmdClear:
			dev.Framebuffer.Clear(cmd.ClearColor)

		case CmdDraw:
			if cmd.Shape != nil {
				switch cmd.Shape.Type {
				case "rect":
					if len(cmd.Shape.Points) >= 2 {
						x := int(cmd.Shape.Points[0][0])
						y := int(cmd.Shape.Points[0][1])
						w := int(cmd.Shape.Points[1][0])
						h := int(cmd.Shape.Points[1][1])
						dev.DrawRect(x, y, w, h, cmd.Shape.Color)
					}
				case "triangle", "polygon":
					dev.DrawPolygon(cmd.Shape.Points, cmd.Shape.Color)
				case "line":
					dev.DrawLineFloat(cmd.Shape.Points, cmd.Shape.Color)
				}
			}

		case CmdImage:
			if cmd.ImageData != nil && cmd.Shape != nil && len(cmd.Shape.Points) > 0 {
				x := int(cmd.Shape.Points[0][0])
				y := int(cmd.Shape.Points[0][1])
				dev.DrawImage(cmd.ImageData.Pixels, cmd.ImageData.Width, cmd.ImageData.Height, x, y)
			}

		case CmdShader:
			if dev.CurrentPipeline != nil && dev.CurrentPipeline.FragmentShader != nil {
				dev.DrawShader(dev.CurrentPipeline.FragmentShader, cmd.ShaderArgs)
			}
		}
	}
}

