package main

import (
	"bufio"
	"crypto/sha256"
	"encoding/binary"
	"encoding/json"
	"flag"
	"fmt"
	"io"
	"net"
	"os"
	"time"
)

type outcome struct {
	Exit    int    `json:"exit"`
	Retry   bool   `json:"retry"`
	Actor   string `json:"actor"`
	Message string `json:"message"`
}

var results = map[string]outcome{
	"installed": {0, false, "none", "installed"},
	"usage":     {2, false, "caller", "use 3dsctl install [--json] [--wait 30s] FILE.cia"},
	"file":      {3, false, "caller", "read a nonempty CIA up to 16 MiB"},
	"offline":   {4, true, "caller", "start the emulator receiver"},
	"waiting":   {5, false, "owner", "waiting for approval on device"},
	"denied":    {6, false, "owner", "denied on device"},
	"expired":   {7, true, "caller", "approval expired"},
	"digest":    {8, false, "caller", "digest mismatch"},
	"invalid":   {9, false, "caller", "invalid CIA or title already present"},
	"storage":   {10, false, "owner", "check device storage"},
	"install":   {11, false, "owner", "check the title database before retrying"},
	"unknown":   {12, false, "owner", "connection lost, check the title database"},
}

func install(path string, wait time.Duration) string {
	f, err := os.Open(path)
	if err != nil {
		return "file"
	}
	defer f.Close()
	info, err := f.Stat()
	if err != nil || !info.Mode().IsRegular() || info.Size() <= 0 || info.Size() > 16<<20 {
		return "file"
	}
	data, err := io.ReadAll(io.LimitReader(f, info.Size()+1))
	if err != nil || int64(len(data)) != info.Size() {
		return "file"
	}
	conn, err := net.DialTimeout("tcp4", "127.0.0.1:35353", 3*time.Second)
	if err != nil {
		return "offline"
	}
	defer conn.Close()
	conn.SetDeadline(time.Now().Add(20 * time.Second))
	digest := sha256.Sum256(data)
	var header [36]byte
	binary.BigEndian.PutUint32(header[:], uint32(len(data)))
	copy(header[4:], digest[:])
	if _, err := conn.Write(header[:]); err != nil {
		return "unknown"
	}
	if _, err := conn.Write(data); err != nil {
		return "unknown"
	}
	reader := bufio.NewReaderSize(conn, 64)
	read := func() string {
		line, err := reader.ReadSlice('\n')
		if err != nil {
			return "unknown"
		}
		code := string(line[:len(line)-1])
		if _, ok := results[code]; !ok {
			return "unknown"
		}
		return code
	}
	status := read()
	if status != "waiting" {
		if status == "installed" {
			return "unknown"
		}
		return status
	}
	if wait == 0 {
		return status
	}
	conn.SetReadDeadline(time.Now().Add(wait))
	return read()
}

func run(args []string) int {
	flags := flag.NewFlagSet("install", flag.ContinueOnError)
	flags.SetOutput(io.Discard)
	wait := flags.Duration("wait", 30*time.Second, "approval timeout")
	machine := false
	var rest []string
	for _, arg := range args {
		if arg == "--json" {
			machine = true
		} else {
			rest = append(rest, arg)
		}
	}
	code := "usage"
	if len(rest) > 0 && rest[0] == "install" && flags.Parse(rest[1:]) == nil && flags.NArg() == 1 && *wait >= 0 && *wait <= time.Minute {
		code = install(flags.Arg(0), *wait)
	}
	result := results[code]
	if machine {
		json.NewEncoder(os.Stdout).Encode(struct {
			Schema int    `json:"schema"`
			Code   string `json:"code"`
			outcome
		}{1, code, result})
	} else {
		fmt.Fprintln(os.Stderr, result.Message)
	}
	return result.Exit
}

func main() { os.Exit(run(os.Args[1:])) }
