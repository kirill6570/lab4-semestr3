package main

import (
	"fmt"
	"testing"
)

func TestTasks(t *testing.T) { selfTest() }
func TestInvalidInputs(t *testing.T) {
	for _, s := range []string{"2025-02-29", "2026-13-01", "2026-04-31", "0000-01-01"} {
		t.Run(s, func(t *testing.T) {
			defer func() {
				if recover() == nil {
					t.Fatal("Некорректная дата принята")
				}
			}()
			dateKey(s)
		})
	}
	for _, s := range []string{"-1", "0.001", "1.", "1.2.3"} {
		t.Run(s, func(t *testing.T) {
			defer func() {
				if recover() == nil {
					t.Fatal("Некорректная сумма принята")
				}
			}()
			money(s)
		})
	}
}
func BenchmarkSynchronization(b *testing.B) {
	for mode, name := range modeNames {
		b.Run(name, func(b *testing.B) {
			for i := 0; i < b.N; i++ {
				race(mode, 4, 100)
			}
		})
	}
}

var benchmarkSum int64

func BenchmarkBank(b *testing.B) {
	data := make([]Transaction, 100000)
	for i := range data {
		data[i] = Transaction{Date: 20260101, Operation: i%4 + 1, Amount: int64(i)}
	}
	for _, workers := range []int{0, 1, 2, 4} {
		b.Run(fmt.Sprint("workers=", workers), func(b *testing.B) {
			for i := 0; i < b.N; i++ {
				if workers == 0 {
					benchmarkSum = sumRange(data, 2, 20260101, 20261231)
				} else {
					benchmarkSum = parallelSum(data, 2, 20260101, 20261231, workers)
				}
			}
		})
	}
}
