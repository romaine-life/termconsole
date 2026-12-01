package termconsole

import (
	"errors"
	"fmt"
	"os"
	"os/exec"
	"strings"
)

// Palette asks tmux for the app's command palette: a popup over the app's
// pane, drawn by the fzt-automate tmux keeps running (tmux's display-picker,
// FZTA-25), so no program starts for it and the console stays the app's. It
// returns the action picked, or "" when the palette was closed.
func (c *Console) Palette(title string, rows []string) (string, error) {
	pane := os.Getenv("TMUX_PANE")
	if pane == "" {
		return "", errors.New("the command palette opens through tmux, and this isn't running in tmux")
	}
	cmd := exec.Command("tmux", "display-picker", "-t", pane, "-b", "none", "#{@fzt-automate}", "pick",
		"--layout=reverse", "--border", "--title="+title, "--nth=1", "--accept-nth=2")
	cmd.Stdin = strings.NewReader(strings.Join(rows, "\n"))
	var stderr strings.Builder
	cmd.Stderr = &stderr
	b, err := cmd.Output()
	if err != nil {
		var exit *exec.ExitError
		if errors.As(err, &exit) && exit.ExitCode() == 130 {
			return "", nil
		}
		if text := strings.TrimSpace(stderr.String()); text != "" {
			return "", fmt.Errorf("command palette: %s", text)
		}
		return "", fmt.Errorf("command palette: %w", err)
	}
	return strings.TrimSpace(string(b)), nil
}
