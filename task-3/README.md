# Задание 3. Управление индикаторами клавиатуры

Горбунов Иван, подгруппа 1

Модуль `kbleds` переключает выбранные индикаторы каждые 200 мс.
Маска задаётся через `/sys/kernel/kbleds/mask`. Таймер чередует выбранную маску и штатную индикацию.

## Зависимости (Ubuntu)

```bash
sudo apt update
sudo apt install build-essential linux-headers-$(uname -r) kmod
```

## Сборка и загрузка

*Команды выполняются из каталога `task-3`.*

```bash
make
sudo insmod ./kbleds.ko
```

## Управление

Значения индикаторов складываются. Scroll Lock — `1`, Num Lock — `2`, Caps Lock — `4`.
Например, при маске `5` мигают Scroll Lock и Caps Lock, при `7` — все три индикатора.

```bash
echo 5 | sudo tee /sys/kernel/kbleds/mask
cat /sys/kernel/kbleds/mask
```

Проверка индикаторов в виртуальной машине из второго терминала

```bash
watch -n 0.1 'grep . /sys/class/leds/input*::*lock/brightness'
```

Индикаторы при маске 5

![Scroll Lock и Caps Lock при маске 5](screenshots/2026-12-25_06-52.jpg)

## Выгрузка и очистка

Выгрузка возвращает штатное управление индикаторами.

```bash
sudo rmmod kbleds
make clean
```
