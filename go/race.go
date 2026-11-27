package main

import (
	"fmt"
	"math/rand"
	"runtime"
	"sort"
	"sync"
	"sync/atomic"
	"time"
)

// Циклический барьер: новое поколение освобождает всех ожидающих.
type Barrier struct {
	mu                           sync.Mutex
	cv                           *sync.Cond
	parties, arrived, generation int
}

func newBarrier(n int) *Barrier { b := &Barrier{parties: n}; b.cv = sync.NewCond(&b.mu); return b }
func (b *Barrier) Wait() {
	b.mu.Lock()
	g := b.generation
	b.arrived++
	if b.arrived == b.parties {
		b.arrived = 0
		b.generation++
		b.cv.Broadcast()
	} else {
		for g == b.generation {
			b.cv.Wait()
		}
	}
	b.mu.Unlock()
}

type SpinLock struct{ flag atomic.Uint32 }

func (s *SpinLock) Lock() {
	for !s.flag.CompareAndSwap(0, 1) {
	}
}
func (s *SpinLock) Unlock() { s.flag.Store(0) }

type SpinWait struct{ flag atomic.Uint32 }

func (s *SpinWait) Lock() {
	n := 0
	for !s.flag.CompareAndSwap(0, 1) {
		n++
		if n < 32 {
			runtime.Gosched()
		} else {
			time.Sleep(time.Microsecond)
		}
	}
}
func (s *SpinWait) Unlock() { s.flag.Store(0) }

type Event struct {
	Worker int
	Symbol byte
}

// Монитор объединяет данные и синхронизированные методы доступа.
type Monitor struct {
	mu     sync.Mutex
	events []Event
}

func (m *Monitor) Append(e Event) { m.mu.Lock(); defer m.mu.Unlock(); m.events = append(m.events, e) }

const (
	ModeMutex = iota
	ModeSemaphore
	ModeBarrier
	ModeSpinLock
	ModeSpinWait
	ModeMonitor
)

var modeNames = []string{"Mutex", "Semaphore", "Barrier", "SpinLock", "SpinWait", "Monitor"}

func race(mode, n, steps int) (time.Duration, []Event) {
	lanes := make([][]byte, n)
	for id := range lanes {
		g := rand.New(rand.NewSource(int64(42 + id)))
		lanes[id] = make([]byte, steps)
		for k := range lanes[id] {
			lanes[id][k] = byte(33 + g.Intn(94))
		}
	}
	events := make([]Event, 0, n*steps)
	cells := make([]byte, n)
	var mu sync.Mutex
	var spin SpinLock
	var adaptive SpinWait
	sem := make(chan struct{}, 1)
	barrier := newBarrier(n)
	start := make(chan struct{})
	monitor := Monitor{events: make([]Event, 0, n*steps)}
	var wg, ready sync.WaitGroup
	wg.Add(n)
	ready.Add(n)
	for id := 0; id < n; id++ {
		go func(id int) {
			defer wg.Done()
			ready.Done()
			<-start
			for k := 0; k < steps; k++ {
				e := Event{id, lanes[id][k]}
				switch mode {
				case ModeMutex:
					mu.Lock()
					events = append(events, e)
					mu.Unlock()
				case ModeSemaphore:
					sem <- struct{}{}
					events = append(events, e)
					<-sem
				case ModeBarrier:
					// Барьер не обеспечивает взаимное исключение: ячейки разные.
					cells[id] = e.Symbol
					barrier.Wait()
					if id == 0 {
						for j := 0; j < n; j++ {
							events = append(events, Event{j, cells[j]})
						}
					}
					barrier.Wait()
				case ModeSpinLock:
					spin.Lock()
					events = append(events, e)
					spin.Unlock()
				case ModeSpinWait:
					adaptive.Lock()
					events = append(events, e)
					adaptive.Unlock()
				case ModeMonitor:
					monitor.Append(e)
				}
			}
		}(id)
	}
	ready.Wait()
	begin := time.Now()
	close(start)
	wg.Wait()
	elapsed := time.Since(begin)
	if mode == ModeMonitor {
		events = monitor.events
	}
	if len(events) != n*steps {
		fail("Потеря событий")
	}
	positions := make([]int, n)
	for _, e := range events {
		if e.Symbol != lanes[e.Worker][positions[e.Worker]] {
			fail("Нарушен порядок дорожки")
		}
		positions[e.Worker]++
	}
	return elapsed, events
}
func runRace() {
	fmt.Println("\nЗадание 1. Гонка горутин и шесть способов синхронизации")
	n := integer("Число горутин [1..32]: ", 1, 32)
	steps := integer("Символов на горутину [1..20000]: ", 1, 20000)
	repeats := integer("Повторов замера [1..20]: ", 1, 20)
	fmt.Println("Время: миллисекунды; без генерации данных и печати.")
	for mode, name := range modeNames {
		warm := steps
		if warm > 100 {
			warm = 100
		}
		race(mode, n, warm)
		times := make([]float64, repeats)
		var events []Event
		for k := range times {
			var elapsed time.Duration
			elapsed, events = race(mode, n, steps)
			times[k] = float64(elapsed) / float64(time.Millisecond)
		}
		sort.Float64s(times)
		median := (times[(len(times)-1)/2] + times[len(times)/2]) / 2
		fmt.Printf("\n%s | min=%.6f | median=%.6f | событий=%d\n", name, times[0], median, len(events))
		lanes := make([][]byte, n)
		finish := []int{}
		for _, e := range events {
			lanes[e.Worker] = append(lanes[e.Worker], e.Symbol)
			if len(lanes[e.Worker]) == steps {
				finish = append(finish, e.Worker)
			}
		}
		for id, lane := range lanes {
			suffix := ""
			if len(lane) > 60 {
				lane = lane[:60]
				suffix = "..."
			}
			fmt.Printf("Дорожка %d |%s%s|\n", id, lane, suffix)
		}
		fmt.Println("Порядок финиша:", finish)
	}
	fmt.Println("Barrier синхронизирует этапы: его время нельзя трактовать как цену блокировки.")
}
