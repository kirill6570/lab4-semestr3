package main

import (
	"bufio"
	"fmt"
	"os"
	"strconv"
	"strings"
	"time"
)

var input = bufio.NewReader(os.Stdin)

func fail(s string) { panic(s) }
func line(prompt string) string {
	fmt.Print(prompt)
	s, e := input.ReadString('\n')
	if e != nil && len(s) == 0 {
		fail("Ввод завершен")
	}
	return strings.TrimSpace(s)
}
func integer(prompt string, lo, hi int) int {
	n, e := strconv.Atoi(line(prompt))
	if e != nil || n < lo || n > hi {
		fail("Неверное целое число или выход за диапазон")
	}
	return n
}
func dateKey(s string) int {
	d, e := time.Parse("2006-01-02", s)
	if e != nil || d.Year() < 1 || len(s) != 10 {
		fail("Некорректная дата, требуется ГГГГ-ММ-ДД")
	}
	return d.Year()*10000 + int(d.Month())*100 + d.Day()
}
func money(s string) int64 {
	a := strings.Split(s, ".")
	if len(a) > 2 || len(a[0]) == 0 || len(a[0]) > 11 {
		fail("Неверная сумма")
	}
	for _, p := range a {
		for _, c := range p {
			if c < '0' || c > '9' {
				fail("Сумма должна быть неотрицательной")
			}
		}
	}
	rub, e := strconv.ParseInt(a[0], 10, 64)
	if e != nil {
		fail("Неверная сумма")
	}
	var kop int64
	if len(a) == 2 {
		if len(a[1]) < 1 || len(a[1]) > 2 {
			fail("Нужно не более двух знаков после точки")
		}
		p := a[1]
		if len(p) == 1 {
			p += "0"
		}
		kop, _ = strconv.ParseInt(p, 10, 64)
	}
	result := rub*100 + kop
	if result > 1000000000000 {
		fail("Максимум 10 миллиардов рублей на запись")
	}
	return result
}
func moneyText(n int64) string { return fmt.Sprintf("%d.%02d", n/100, n%100) }
func resourceRow(prompt string, n int) []int {
	f := strings.Fields(line(prompt))
	if len(f) != n {
		fail("Неверное число ресурсов")
	}
	v := make([]int, n)
	for i, s := range f {
		x, e := strconv.Atoi(s)
		if e != nil || x < 0 || x > 1000000 {
			fail("Неверный вектор ресурсов")
		}
		v[i] = x
	}
	return v
}

// Номера пунктов меню имеют понятные имена в коде.
const (
	TaskExit = iota
	TaskRace
	TaskBankOperations
	TaskBanker
)

func run(task int) {
	switch task {
	case TaskRace:
		runRace()
	case TaskBankOperations:
		runBank()
	case TaskBanker:
		runBanker()
	}
}
func main() {
	defer func() {
		if e := recover(); e != nil {
			fmt.Fprintln(os.Stderr, "Ошибка:", e)
			os.Exit(1)
		}
	}()
	if len(os.Args) == 2 {
		if os.Args[1] == "--self-test" {
			selfTest()
			fmt.Println("SELF_TEST_OK")
			return
		}
		n, e := strconv.Atoi(os.Args[1])
		if e != nil || n < TaskRace || n > TaskBanker {
			fail("Аргумент: 1, 2, 3 или --self-test")
		}
		run(n)
		return
	}
	if len(os.Args) != 1 {
		fail("Слишком много аргументов")
	}
	for {
		fmt.Println("\nЛР4: 1 — ASCII-гонка, 2 — банковские операции, 3 — банкир, 0 — выход")
		n := integer("Выбор: ", TaskExit, TaskBanker)
		if n == TaskExit {
			return
		}
		run(n)
	}
}
