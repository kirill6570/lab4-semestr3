package main

import "fmt"

type Banker struct {
	Allocation, Maximum [][]int
	Available           []int
}

func demoBanker() Banker {
	return Banker{[][]int{{0, 1, 0}, {2, 0, 0}, {3, 0, 2}, {2, 1, 1}, {0, 0, 2}}, [][]int{{7, 5, 3}, {3, 2, 2}, {9, 0, 2}, {2, 2, 2}, {4, 3, 3}}, []int{3, 3, 2}}
}
func (b Banker) Validate() {
	if len(b.Allocation) == 0 || len(b.Allocation) != len(b.Maximum) || len(b.Available) == 0 {
		fail("Неверные размеры матриц")
	}
	for _, x := range b.Available {
		if x < 0 || x > 1000000 {
			fail("Неверное число ресурсов")
		}
	}
	for i, row := range b.Allocation {
		if len(row) != len(b.Available) || len(b.Maximum[i]) != len(b.Available) {
			fail("Неверные размеры строк")
		}
		for j, x := range row {
			if x < 0 || b.Maximum[i][j] < x || b.Maximum[i][j] > 1000000 {
				fail("Требуется 0 <= Allocation <= Max <= 1000000")
			}
		}
	}
}
func (b Banker) SafeSequence() []int {
	b.Validate()
	work := append([]int(nil), b.Available...)
	done := make([]bool, len(b.Allocation))
	seq := []int{}
	for len(seq) < len(done) {
		progress := false
		for i, row := range b.Allocation {
			if done[i] {
				continue
			}
			enough := true
			for j, x := range row {
				if b.Maximum[i][j]-x > work[j] {
					enough = false
				}
			}
			if enough {
				for j, x := range row {
					work[j] += x
				}
				done[i] = true
				seq = append(seq, i)
				progress = true
			}
		}
		if !progress {
			return nil
		}
	}
	return seq
}
func (b *Banker) Request(pid int, req []int) string {
	b.Validate()
	if pid < 0 || pid >= len(b.Allocation) || len(req) != len(b.Available) {
		return "INVALID"
	}
	for j, x := range req {
		if x < 0 || x > b.Maximum[pid][j]-b.Allocation[pid][j] {
			return "EXCEEDS_NEED"
		}
	}
	for j, x := range req {
		if x > b.Available[j] {
			return "WAIT_AVAILABLE"
		}
	}
	// Глубокая копия нужна, чтобы отклоненный запрос не изменил исходное состояние.
	trial := Banker{Maximum: b.Maximum, Available: append([]int(nil), b.Available...), Allocation: make([][]int, len(b.Allocation))}
	for i, row := range b.Allocation {
		trial.Allocation[i] = append([]int(nil), row...)
	}
	for j, x := range req {
		trial.Available[j] -= x
		trial.Allocation[pid][j] += x
	}
	if len(trial.SafeSequence()) == 0 {
		return "WAIT_UNSAFE"
	}
	*b = trial
	return "GRANTED"
}
func (b Banker) Show() {
	fmt.Println("PID | Allocation | Max | Need")
	for i, row := range b.Allocation {
		need := make([]int, len(row))
		for j, x := range row {
			need[j] = b.Maximum[i][j] - x
		}
		fmt.Printf("P%d | %v | %v | %v\n", i, row, b.Maximum[i], need)
	}
	fmt.Println("Available:", b.Available)
	seq := b.SafeSequence()
	if len(seq) == 0 {
		fmt.Println("Небезопасное состояние: безопасная последовательность не найдена. Это не доказательство deadlock.")
	} else {
		fmt.Print("Безопасная последовательность: ")
		for _, p := range seq {
			fmt.Printf("P%d ", p)
		}
		fmt.Println()
	}
}
func runBanker() {
	fmt.Println("\nЗадание 3, вариант 1. Алгоритм банкира")
	mode := integer("1 — контрольный пример, 2 — ручной ввод: ", 1, 2)
	var b Banker
	if mode == 1 {
		b = demoBanker()
	} else {
		n := integer("Процессов [1..100]: ", 1, 100)
		m := integer("Видов ресурсов [1..20]: ", 1, 20)
		b.Available = resourceRow("Available, числа через пробел: ", m)
		b.Allocation = make([][]int, n)
		b.Maximum = make([][]int, n)
		for i := 0; i < n; i++ {
			b.Allocation[i] = resourceRow(fmt.Sprintf("Allocation P%d: ", i), m)
		}
		for i := 0; i < n; i++ {
			b.Maximum[i] = resourceRow(fmt.Sprintf("Max P%d: ", i), m)
		}
	}
	b.Validate()
	b.Show()
	for integer("1 — запрос ресурсов, 0 — назад: ", 0, 1) == 1 {
		pid := integer("Номер процесса (с нуля): ", 0, len(b.Allocation)-1)
		req := resourceRow("Запрос, числа через пробел: ", len(b.Available))
		status := b.Request(pid, req)
		fmt.Println("Результат запроса:", status)
		if status == "GRANTED" {
			fmt.Println("Ресурсы выделены.")
		} else if status == "EXCEEDS_NEED" {
			fmt.Println("Запрос превышает оставшуюся потребность.")
		} else {
			fmt.Println("Запрос не выдан, состояние сохранено.")
		}
		b.Show()
	}
}
func selfTest() {
	for mode := 0; mode < 6; mode++ {
		for _, n := range []int{1, 2, 4} {
			race(mode, n, 31)
		}
	}
	data := []Transaction{{Date: 20260101, Operation: 2, Amount: 10}, {Date: 20260131, Operation: 2, Amount: 20}, {Date: 20260201, Operation: 2, Amount: 999}, {Date: 20260115, Operation: 1, Amount: 999}}
	for _, n := range []int{1, 2, 3, 8} {
		if parallelSum(data, 2, 20260101, 20260131, n) != 30 {
			fail("Ошибка суммы")
		}
	}
	if parallelSum(nil, 2, 1, 2, 4) != 0 || money("0.01") != 1 || dateKey("2024-02-29") != 20240229 {
		fail("Ошибка границ")
	}
	b := demoBanker()
	if fmt.Sprint(b.SafeSequence()) != "[1 3 4 0 2]" {
		fail("Неверная последовательность")
	}
	if b.Request(0, []int{0, 0, 2}) != "WAIT_UNSAFE" || fmt.Sprint(b.Available) != "[3 3 2]" {
		fail("Ошибка отката")
	}
	if b.Request(1, []int{1, 0, 2}) != "GRANTED" || fmt.Sprint(b.Available) != "[2 3 0]" {
		fail("Ошибка выдачи")
	}
	if b.Request(1, []int{2, 0, 0}) != "EXCEEDS_NEED" {
		fail("Ошибка потребности")
	}
	unsafe := Banker{[][]int{{1}, {1}}, [][]int{{2}, {2}}, []int{0}}
	if len(unsafe.SafeSequence()) != 0 {
		fail("Не обнаружено небезопасное состояние")
	}
}
