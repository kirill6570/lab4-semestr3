package main

import (
	"fmt"
	"math/rand"
	"strings"
	"sync"
	"time"
)

type Transaction struct {
	Holder, Card    string
	Date, Operation int
	Amount          int64
}

func sumRange(data []Transaction, op, from, to int) int64 {
	var sum int64
	for _, t := range data {
		if t.Operation == op && t.Date >= from && t.Date <= to {
			sum += t.Amount
		}
	}
	return sum
}
func parallelSum(data []Transaction, op, from, to, workers int) int64 {
	if workers < 1 {
		fail("Число горутин должно быть положительным")
	}
	if len(data) == 0 {
		return 0
	}
	if workers > len(data) {
		workers = len(data)
	}
	sums := make([]int64, workers)
	var wg sync.WaitGroup
	wg.Add(workers)
	for id := 0; id < workers; id++ {
		go func(id int) {
			defer wg.Done()
			begin, end := len(data)*id/workers, len(data)*(id+1)/workers
			sums[id] = sumRange(data[begin:end], op, from, to)
		}(id)
	}
	wg.Wait()
	var result int64
	for _, s := range sums {
		result += s
	}
	return result
}
func runBank() {
	fmt.Println("\nЗадание 2, вариант 10. Сумма банковских операций, границы дат включены")
	n := integer("Число записей [0..1000000]: ", 0, 1000000)
	workers := integer("Горутин [1..64]: ", 1, 64)
	mode := integer("Ввод: 1 — вручную, 2 — генерация: ", 1, 2)
	data := make([]Transaction, n)
	gen := rand.New(rand.NewSource(42))
	for i := range data {
		var t Transaction
		if mode == 1 {
			fmt.Println("Запись", i+1)
			t.Holder = line("ФИО: ")
			if t.Holder == "" {
				fail("Пустое ФИО")
			}
			t.Card = line("Номер карты (12..19 цифр): ")
			if len(t.Card) < 12 || len(t.Card) > 19 || strings.Trim(t.Card, "0123456789") != "" {
				fail("Неверный номер карты")
			}
			t.Date = dateKey(line("Дата ГГГГ-ММ-ДД: "))
			t.Operation = integer("Операция 1-пополнение 2-снятие 3-перевод 4-оплата: ", 1, 4)
			t.Amount = money(line("Сумма: "))
		} else {
			t.Holder = fmt.Sprint("Вкладчик ", i+1)
			t.Card = fmt.Sprint(4000000000000000 + int64(i))
			t.Date = 20260000 + (gen.Intn(12)+1)*100 + gen.Intn(28) + 1
			t.Operation = gen.Intn(4) + 1
			t.Amount = int64(gen.Intn(100000000))
		}
		data[i] = t
	}
	op := integer("Искомая операция [1..4]: ", 1, 4)
	from := dateKey(line("Начало периода ГГГГ-ММ-ДД: "))
	to := dateKey(line("Конец периода ГГГГ-ММ-ДД: "))
	if from > to {
		fail("Начало периода позже конца")
	}
	begin := time.Now()
	a := sumRange(data, op, from, to)
	one := time.Since(begin)
	begin = time.Now()
	b := parallelSum(data, op, from, to, workers)
	many := time.Since(begin)
	fmt.Printf("Без многопоточности: %s руб.; %.6f мс\nС многопоточностью: %s руб.; %.6f мс\n", moneyText(a), float64(one)/float64(time.Millisecond), moneyText(b), float64(many)/float64(time.Millisecond))
	if a != b {
		fail("Результаты не совпадают")
	}
	fmt.Println("Результаты совпадают: ДА")
	if many > 0 {
		fmt.Printf("Ускорение: %.6f\n", float64(one)/float64(many))
	}
}
