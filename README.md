# FundAlgsFom

## Фундаментальные алгоритмы

В каждом паке по десять заданий на C. В описании каждого пака есть примеры запуска.

- [Пак 1](pack1/README.md)
- [Пак 2](pack2/README.md)
- [Пак 3](pack3/README.md)

## Сборка и проверка в Linux или WSL

Из корня репозитория запусти команды для нужного пака.

```sh
make -C pack1 check
make -C pack2 check
make -C pack3 check
```

Для проверки памяти установи Valgrind и замени `check` на `memcheck`.
