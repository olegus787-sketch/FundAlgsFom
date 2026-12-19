# Фундаментальные алгоритмы. Пак 1

Каждый исходник labN.c содержит отдельную программу. Из папки pack1 выполните `make`. Для файловых задач нужны разные пути для ввода и вывода. Примеры готовы для запуска в Ubuntu или WSL.

| № | Запуск | Что проверить |
|---|---|---|
| 1 | `./lab1 25 -h` | Кратные: 25, 50, 75, 100. Другие примеры: `./lab1 13 /p`, `./lab1 255 -s`, `./lab1 3 -e`, `./lab1 5 -a`, `./lab1 5 -f`. |
| 2 | `./lab2 0.00001` | Для каждой из пяти констант сравнить три столбца. Например, для π они должны отличаться от 3.14159265 менее чем на заданную точность. |
| 3 | `./lab3 -t 0.00001 3 4 5` | Прямоугольный треугольник. Ещё: `./lab3 -m 12 3`, `./lab3 -q 0.00001 1 -3 2`. |
| 4 | `./lab4 -d examples/text.txt` | Открыть examples/out_text.txt. Из первой строки исчезнет 123. Для букв: `./lab4 -ni examples/text.txt result.txt`, затем `cat result.txt`. |
| 5 | `./lab5 0.00001 0.5` | Сначала ε, затем x. Четыре суммы, затем четыре интеграла. При x=1 третий ряд расходится. |
| 6 | `./lab6` | Демонстрация всех шести функций, в том числе двух уравнений для дихотомии. Для числа Капрекара пробуем разрезать квадрат на две части с ненулевой правой частью. |
| 7 | `./lab7 -r examples/words.txt examples/short.txt result.txt` | Начало: ONE cat TWO dog THREE. Для преобразования слов: `./lab7 -a examples/words.txt result.txt`. |
| 8 | `./lab8 examples/bases.txt result.txt` | Для 00102 результат — 102, основание 3, значение 11. |
| 9 | `./lab9 -5 8` | В первой части меняются места первого минимума и первого максимума. Во второй вычисляется весь C, выводятся первые десять элементов массивов. |
| 10 | `./lab10 < examples/console.txt` | В исходной системе 16 максимум F, сумма 7. Та же пара выводится в основаниях 9, 18, 27 и 36. |

## Проверка памяти

В Ubuntu или терминале Ubuntu в WSL один раз выполните:

```sh
sudo apt update
sudo apt install valgrind
valgrind --version
```

Соберите программы командой `make`. В Makefile включён флаг `-g`, поэтому в сообщениях об ошибках будут номера строк. Примеры для всех программ, использующих динамическую память:

```sh
valgrind --leak-check=full --show-leak-kinds=all --error-exitcode=1 ./lab4 -d examples/text.txt
valgrind --leak-check=full --show-leak-kinds=all --error-exitcode=1 ./lab6
valgrind --leak-check=full --show-leak-kinds=all --error-exitcode=1 ./lab7 -r examples/words.txt examples/short.txt result.txt
valgrind --leak-check=full --show-leak-kinds=all --error-exitcode=1 ./lab8 examples/bases.txt result.txt
valgrind --leak-check=full --show-leak-kinds=all --error-exitcode=1 ./lab9 -5 8
valgrind --leak-check=full --show-leak-kinds=all --error-exitcode=1 ./lab10 < examples/console.txt
```

Ищите в конце отчёта `in use at exit: 0 bytes in 0 blocks` и `ERROR SUMMARY: 0 errors`. Это результат одного запуска. Для проверки освобождения памяти после ошибки попробуйте также `printf '16 FF ? Stop\n' | valgrind --leak-check=full ./lab10`.

Числа в целочисленных задачах ограничены типами C. Для численных методов слишком высокая точность или слишком большое по модулю значение x могут превысить возможности типа или лимит итераций.

## Автоматические проверки

Команда `make check` проверяет примеры всех десяти заданий. Команда `make memcheck` запускает их под Valgrind.
