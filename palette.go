package termconsole

import (
	"errors"
	"fmt"
	"os"
	"os/exec"
	"path/filepath"
	"strings"
)

// Palette temporarily lends the console to the managed fzt program. Native
// input is polled by the owner, so no blocked reader steals the palette's keys.
func (c *Console) Palette(title string, rows []string) (selection string, err error) {
	fzt := filepath.Join(os.Getenv("ProgramFiles"), "at-home", "fzt", "current", "fzt.exe")
	if _, err = os.Stat(fzt); err != nil {
		return "", fmt.Errorf("command palette needs the managed fzt installation: %w", err)
	}
	c.Restore()
	defer func() { err = errors.Join(err, c.Resume()) }()
	cmd := exec.Command(fzt, "--layout=reverse", "--border", "--title="+title, "--nth=1", "--accept-nth=2")
	cmd.Stdin = strings.NewReader(strings.Join(rows, "\n"))
	cmd.Stderr = os.Stderr
	b, err := cmd.Output()
	if err != nil {
		var exit *exec.ExitError
		if errors.As(err, &exit) && exit.ExitCode() == 130 {
			return "", nil
		}
		return "", fmt.Errorf("command palette: %w", err)
	}
	return strings.TrimSpace(string(b)), nil
}
