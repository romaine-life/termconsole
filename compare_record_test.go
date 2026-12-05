//go:build windows

package termconsole

import (
	"encoding/json"
	"os"
	"syscall"
	"testing"
)

// TestRecordCompare writes the answers the Rust crate (rust/) is compared with: keyName
// for every virtual-key code against a spread of characters and control-key states, and
// QuoteProgram for odd paths. Run with TERMCONSOLE_RECORD=1.
func TestRecordCompare(t *testing.T) {
	if os.Getenv("TERMCONSOLE_RECORD") == "" {
		t.Skip("set TERMCONSOLE_RECORD=1 to record compare/cases.jsonl")
	}
	if err := os.MkdirAll("compare", 0o755); err != nil {
		t.Fatal(err)
	}
	f, err := os.Create("compare/cases.jsonl")
	if err != nil {
		t.Fatal(err)
	}
	defer f.Close()
	enc := json.NewEncoder(f)
	for vk := 0; vk < 256; vk++ {
		for _, ch := range []uint16{0, 1, 3, 9, 13, 27, 32, 'a', 'Q', '~', 127, 128, 0xe9, 0x263a, 0xd83d} {
			for _, state := range []uint32{0, 0x04, 0x08, 0x0c, 0x10, 0x1f} {
				enc.Encode(map[string]any{"key": []any{vk, ch, state}, "want": keyName(uint16(vk), ch, state)})
			}
		}
	}
	for _, p := range []string{"", "a", "a b", "a\tb", `C:\Program Files\x.exe`, `C:\x.exe`, `a"b`, `a\"b`,
		`a b\`, `a "b" \`, `\server\share\x y\`, `"`, `\`, `\`, `" "`, "é x", `a\b c\`} {
		enc.Encode(map[string]any{"quote": p, "want": syscall.EscapeArg(p)})
	}
}
