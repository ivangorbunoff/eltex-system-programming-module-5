# Задание 4. Обработка данных через символьное устройство

Горбунов Иван, подгруппа 1

Символьный драйвер с XOR-обфускацией `/dev/chardev`. Модуль реализует двусторонний канал обмена данными с преобразованием: при вызове write() драйвер побайтово применяет операцию XOR `0x01` к входному буферу и сохраняет результат в память ядра, с перезаписью при повторном обращении. При вызове read() возвращает модифицированную последовательность байтов.


## Зависимости (Ubuntu)

```bash
sudo apt update
sudo apt install build-essential linux-headers-$(uname -r) kmod
```

## Сборка и загрузка

*Команды выполняются из каталога `task-4`.*

```bash
make
sudo insmod ./chardev.ko
ls -l /dev/chardev
```

## Проверка

```bash
printf 'Hello\n' | sudo tee /dev/chardev >/dev/null
sudo cat /dev/chardev
sudo od -An -tx1 /dev/chardev
```

Загрузка модуля и проверка

![Загрузка модуля и проверка](screenshoots/2026-12-26_00-41.jpg)

## Выгрузка и очистка

```bash
sudo rmmod chardev
make clean
```
