package main

import "C"
import "sync"

const workerCount = 4

var workers sync.WaitGroup

type task struct {
	a, b   byte
	result chan byte
}

var workerChannel = make(chan task)

func worker() {
	for t := range workerChannel {
		t.result <- t.a + t.b
	}
}

func init() {
	for range workerCount {
		workers.Go(worker)
	}
}

func cleanup() {
	close(workerChannel)
	workers.Wait()
}

//export Add
func Add(a, b byte) byte {
	var t = task{a: a, b: b, result: make(chan byte)}
	workerChannel <- t
	return <-t.result
}

//export OnUnload
func OnUnload() {
	cleanup()
}

func main() {
	// nop
}
