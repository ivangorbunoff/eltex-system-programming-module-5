# Задание 1. Модуль ядра Hello World

Горбунов Иван, подгруппа 1

Модуль `hello` выводит в журнал ядра `Hello, World!` при загрузке и `Goodbye, World!` при выгрузке.

## Зависимости (Ubuntu)

```bash
sudo apt update
sudo apt install build-essential linux-headers-$(uname -r) kmod
```

## Сборка

*Все команды выполняются из каталога `task-1`.*

```bash
make
modinfo ./hello.ko
```

Метаданные модуля:

![Метаданные модуля](screenshots/2026-12-18_22-51.jpg)

## Загрузка

```bash
sudo insmod ./hello.ko
grep '^hello ' /proc/modules
sudo dmesg | grep -E 'hello:|Hello, World!' | tail -n 6
```

Загрузка модуля:

![Загрузка модуля](screenshots/2026-12-19_00-26.jpg)

## Проверка

```bash
cat /proc/sys/kernel/tainted
cat /sys/module/hello/taint
sudo insmod ./hello.ko
```

Флаги `POE` означают, что ядро не распознало лицензию как GPL-совместимую (`P`),
модуль собран отдельно от ядра (`O`) и не подписан (`E`).
При повторной загрузке ожидается ошибка `File exists`.

Журнал ядра, флаги POE и повторная загрузка:

![Журнал ядра, флаги POE и повторная загрузка](screenshots/2026-12-19_00-30.jpg)

## Выгрузка

```bash
sudo rmmod hello
lsmod | grep '^hello '
sudo dmesg | grep -F 'Goodbye, World!' | tail -n 1
```

Выгрузка модуля

![Выгрузка модуля](screenshots/2026-12-19_01-14.jpg)

## Очистка

```bash
make clean
```
