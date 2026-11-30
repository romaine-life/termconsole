//go:build !windows

package termconsole

import (
	"fmt"
	"os"
)

func QuoteProgram(path string) string { return path }

type Console struct{}

func Open() (*Console, error) {
	return nil, fmt.Errorf("the interactive dashboard currently runs on the home Windows terminals; use activity snapshot for a rendered frame")
}
func (c *Console) Resume() error           { return nil }
func (c *Console) Restore()                {}
func (c *Console) Size() (int, int)        { return 80, 24 }
func (c *Console) Keys() ([]string, error) { return nil, nil }

// VT reports whether f is a terminal.
func VT(f *os.File) bool {
	info, err := f.Stat()
	return err == nil && info.Mode()&os.ModeCharDevice != 0
}

// Width is 80 off Windows, where nothing yet draws to its width.
func Width(*os.File) int { return 80 }
