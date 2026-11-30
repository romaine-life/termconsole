package termconsole

import (
	"context"
	"fmt"
	"os"
	"os/exec"
	"strings"
	"testing"
	"time"
)

func TestSelectionConsoleHelper(t *testing.T) {
	if os.Getenv("TERMCONSOLE_SELECTION_HELPER") == "" {
		return
	}
	c, err := Open()
	if err != nil {
		t.Fatal(err)
	}
	defer c.Restore()
	// Palette lending must restore the selection-friendly input mode too.
	c.Restore()
	if err := c.Resume(); err != nil {
		t.Fatal(err)
	}
	for deadline := time.Now().Add(30 * time.Second); time.Now().Before(deadline); {
		fmt.Print("\x1b[3;3HSELECTABLE_TEXT")
		keys, err := c.Keys()
		if err != nil {
			t.Fatal(err)
		}
		for _, key := range keys {
			if key == "q" {
				return
			}
		}
		time.Sleep(25 * time.Millisecond)
	}
}

func TestKeyNames(t *testing.T) {
	const left, shift, f5, ctrl = 0x25, 0x10, 0x74, 0x0008
	for _, c := range []struct {
		vk, ch uint16
		state  uint32
		want   string
	}{
		{0x51, 'q', 0, "q"},
		{0x43, 3, ctrl, "q"},
		{0x26, 0, 0, "up"},
		{0x0d, 13, 0, "enter"},
		{0x1b, 27, 0, "escape"},
		{left, 0, 0, OtherKey},
		{f5, 0, 0, OtherKey},
		{0xc0, 0xe9, 0, OtherKey},
		{shift, 0, 0, ""},
		{0x11, 0, 0, ""},
		{0x12, 0, 0, ""},
	} {
		if got := keyName(c.vk, c.ch, c.state); got != c.want {
			t.Errorf("keyName(%#x, %#x) = %q, want %q", c.vk, c.ch, got, c.want)
		}
	}
}

func TestConsoleSupportsTerminalDragSelection(t *testing.T) {
	tmux := os.Getenv("CLAUDE_PANE_TEST_TMUX")
	if tmux == "" {
		t.Skip("set CLAUDE_PANE_TEST_TMUX to the packaged native tmux")
	}
	inner, outer := fmt.Sprintf("selection-%d-inner", os.Getpid()), fmt.Sprintf("selection-%d-outer", os.Getpid())
	run := func(server string, args ...string) string {
		t.Helper()
		ctx, cancel := context.WithTimeout(context.Background(), 10*time.Second)
		defer cancel()
		out, err := exec.CommandContext(ctx, tmux, append([]string{"-L", server}, args...)...).CombinedOutput()
		if err != nil {
			t.Fatalf("%s %v: %v: %s", server, args, err, out)
		}
		return strings.TrimSpace(string(out))
	}
	for _, server := range []string{inner, outer} {
		t.Cleanup(func() {
			ctx, cancel := context.WithTimeout(context.Background(), 10*time.Second)
			defer cancel()
			_ = exec.CommandContext(ctx, tmux, "-L", server, "kill-server").Run()
		})
	}
	run(inner, "-f", "NUL", "new-session", "-d", "-x", "100", "-y", "24", "-s", "test", "-e", "TERMCONSOLE_SELECTION_HELPER=1", os.Args[0], "-test.run=^TestSelectionConsoleHelper$")
	run(inner, "set-option", "-g", "mouse", "on")
	run(inner, "set-option", "-g", "status", "off")
	run(inner, "set-option", "-g", "set-clipboard", "off")
	run(outer, "-f", "NUL", "new-session", "-d", "-x", "100", "-y", "24", "-s", "test", tmux, "-L", inner, "attach-session", "-t", "test")
	run(outer, "set-option", "-g", "status", "off")
	wait := func(condition func() bool) {
		t.Helper()
		for deadline := time.Now().Add(10 * time.Second); time.Now().Before(deadline); {
			if condition() {
				return
			}
			time.Sleep(25 * time.Millisecond)
		}
		t.Fatal("terminal selection did not converge")
	}
	wait(func() bool { return strings.Contains(run(outer, "capture-pane", "-p"), "SELECTABLE_TEXT") })
	if got := run(inner, "display-message", "-p", "#{mouse_any_flag}"); got != "0" {
		t.Fatal("console stole mouse selection:", got)
	}
	run(outer, "send-keys", "-l", "\x1b[<0;3;3M\x1b[<32;18;3M")
	wait(func() bool {
		return run(inner, "display-message", "-p", "#{pane_in_mode}|#{selection_present}") == "1|1"
	})
	run(outer, "send-keys", "-l", "\x1b[<0;18;3m")
	wait(func() bool { return run(inner, "display-message", "-p", "#{pane_in_mode}") == "0" })
	if got := run(inner, "show-buffer"); got != "SELECTABLE_TEXT" {
		t.Fatalf("copied %q", got)
	}
}
