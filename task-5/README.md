# Задание 5. Обмен данными через Netlink

Горбунов Иван, подгруппа 1

Клиент отправляет произвольный текст через Netlink. Модуль делает запись текста в журнал и возвращает версию ядра, количество активных CPU и время работы системы.

## Зависимости (Ubuntu)

```bash
sudo apt update
sudo apt install build-essential linux-headers-$(uname -r) kmod
```

## Сборка и загрузка

*Команды выполняются из каталога `task-5`.*

```bash
make
sudo insmod ./netlink_lab.ko
```

## Проверка

```bash
./client 'Hello from userspace'
sudo dmesg | grep -F 'netlink_lab: received:' | tail -n 1
```

Запрос клиента, ответ ядра и запись в журнале

![Обмен сообщениями через Netlink](screenshots/2026-12-26_07-37.jpg)

## Выгрузка и очистка

```bash
sudo rmmod netlink_lab
make clean
```
