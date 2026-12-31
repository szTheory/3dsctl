package main

import (
	"fmt"
	"os"
	"strings"
	"testing"
)

func TestDocumentedResults(t *testing.T) {
	readme, err := os.ReadFile("README.md")
	if err != nil {
		t.Fatal(err)
	}
	seen := map[int]bool{}
	for code, result := range results {
		retry := "no"
		if result.Retry {
			retry = "yes"
		}
		row := fmt.Sprintf("| %s | %d | %s | %s |", code, result.Exit, retry, result.Actor)
		if !strings.Contains(string(readme), row) || seen[result.Exit] || result.Message == "" {
			t.Errorf("missing, incomplete or duplicate result %s", row)
		}
		seen[result.Exit] = true
	}
	if len(seen) == 0 || !seen[0] || results["installed"].Exit != 0 || results["waiting"].Exit == 0 {
		t.Fatal("invalid success or waiting status")
	}
}
