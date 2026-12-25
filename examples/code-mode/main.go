package main

import "fmt"

func main() {
	values := []int{1, 2, 3}
	total := 0
	for _, value := range values {
		total += value
	}
	fmt.Println("total:", total)
}
