package threadwin_test

import (
	"bytes"
	"os"
	"os/exec"
	"testing"
)

func TestKillModuleOSThreadsDll(t *testing.T) {
	defer os.RemoveAll("testdata/out")
	cmd := exec.Command("go", "build", "-buildmode=c-shared", "-o", "out/mylib.dll", "dll.go")
	cmd.Dir = "testdata"
	cmd.Stdout = os.Stdout
	var stdErr bytes.Buffer
	cmd.Stderr = &stdErr
	err := cmd.Run()
	if err != nil {
		t.Fatalf("Failed to build mylib.dll: %v\n%v", err, stdErr.String())
	}

	cmd = exec.Command("gcc", "-o", "out/test.exe", "exe.c")
	cmd.Dir = "testdata"
	cmd.Stdout = os.Stdout
	stdErr.Reset()
	cmd.Stderr = &stdErr
	err = cmd.Run()
	if err != nil {
		t.Fatalf("Failed to build test.exe: %v\n%s", err, stdErr.String())
	}

	cmd = exec.Command("./test.exe")
	cmd.Dir = "testdata/out"
	var stdOut bytes.Buffer
	cmd.Stdout = &stdOut
	stdErr.Reset()
	cmd.Stderr = &stdErr
	err = cmd.Run()
	if err != nil {
		t.Fatalf("Failed to run test.exe: %v\n%s", err, stdErr.String())
	}
	if outString := stdOut.String(); outString != "1+2=3\r\n1+2=3\r\n1+2=3\r\n" {
		t.Fatalf("Unexpected output from test.exe: %s", outString)
	}
}
