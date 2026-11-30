//go:build windows

package termconsole

import (
	"encoding/binary"
	"fmt"
	"os"
	"syscall"
	"unsafe"

	"golang.org/x/sys/windows"
)

var readConsoleInput = windows.NewLazySystemDLL("kernel32.dll").NewProc("ReadConsoleInputW")

func QuoteProgram(path string) string { return syscall.EscapeArg(path) }

type Console struct {
	in, out       windows.Handle
	oldIn, oldOut uint32
}

// Open leaves the mouse with the terminal, so a drag selects text and tmux turns
// the wheel into arrow keys.
func Open() (*Console, error) {
	c := &Console{in: windows.Stdin, out: windows.Stdout}
	if err := windows.GetConsoleMode(c.in, &c.oldIn); err != nil {
		return nil, fmt.Errorf("open dashboard input: %w", err)
	}
	if err := windows.GetConsoleMode(c.out, &c.oldOut); err != nil {
		return nil, fmt.Errorf("open dashboard output: %w", err)
	}
	if err := c.Resume(); err != nil {
		return nil, err
	}
	return c, nil
}
func (c *Console) Resume() error {
	// Read input records on the UI thread. There is no input goroutine left to
	// steal keys when the real fzt palette takes ownership of the console.
	if err := windows.SetConsoleMode(c.in, windows.ENABLE_EXTENDED_FLAGS|windows.ENABLE_WINDOW_INPUT); err != nil {
		return err
	}
	return windows.SetConsoleMode(c.out, c.oldOut|0x04)
}
func (c *Console) Restore() {
	windows.SetConsoleMode(c.in, c.oldIn)
	windows.SetConsoleMode(c.out, c.oldOut)
}
func (c *Console) Size() (int, int) {
	var info windows.ConsoleScreenBufferInfo
	if windows.GetConsoleScreenBufferInfo(c.out, &info) != nil {
		return 80, 24
	}
	return int(info.Window.Right-info.Window.Left) + 1, int(info.Window.Bottom-info.Window.Top) + 1
}

func (c *Console) Keys() ([]string, error) {
	var n uint32
	if err := windows.GetNumberOfConsoleInputEvents(c.in, &n); err != nil {
		return nil, err
	}
	if n == 0 {
		return nil, nil
	}
	var records [64][20]byte
	var read uint32
	ok, _, err := readConsoleInput.Call(uintptr(c.in), uintptr(unsafe.Pointer(&records[0])), uintptr(min(n, 64)), uintptr(unsafe.Pointer(&read)))
	if ok == 0 {
		return nil, err
	}
	var keys []string
	for _, r := range records[:read] {
		if binary.LittleEndian.Uint16(r[:2]) != 1 || binary.LittleEndian.Uint32(r[4:8]) == 0 {
			continue
		}
		vk := binary.LittleEndian.Uint16(r[10:12])
		ch := binary.LittleEndian.Uint16(r[14:16])
		state := binary.LittleEndian.Uint32(r[16:20])
		if key := keyName(vk, ch, state); key != "" {
			keys = append(keys, key)
		}
	}
	return keys, nil
}

// keyName returns "" for a modifier held alone, and OtherKey for a real key with
// no name here, so an "any key" prompt hears every key a person would press.
func keyName(vk, ch uint16, state uint32) string {
	if vk == 0x43 && state&0x0c != 0 {
		return "q"
	}
	switch vk {
	case 0x26:
		return "up"
	case 0x28:
		return "down"
	case 0x21:
		return "pageup"
	case 0x22:
		return "pagedown"
	case 0x24:
		return "home"
	case 0x23:
		return "end"
	case 0x0d:
		return "enter"
	case 0x1b:
		return "escape"
	case 0x00, 0x10, 0x11, 0x12, 0x14, 0x5b, 0x5c, 0x90, 0x91, 0xa0, 0xa1, 0xa2, 0xa3, 0xa4, 0xa5:
		return ""
	}
	if ch > 0 && ch < 128 {
		return string(rune(ch))
	}
	return OtherKey
}

// VT reports whether f is a console, turning on its escape sequences if so.
func VT(f *os.File) bool {
	var mode uint32
	h := windows.Handle(f.Fd())
	if windows.GetConsoleMode(h, &mode) != nil {
		return false
	}
	windows.SetConsoleMode(h, mode|windows.ENABLE_VIRTUAL_TERMINAL_PROCESSING)
	return true
}

// Width is the console's width in columns, 80 when f has none.
func Width(f *os.File) int {
	var info windows.ConsoleScreenBufferInfo
	if windows.GetConsoleScreenBufferInfo(windows.Handle(f.Fd()), &info) != nil {
		return 80
	}
	return int(info.Window.Right-info.Window.Left) + 1
}
