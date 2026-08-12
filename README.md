# CContain - Simple Linux Container in C++

Это учебный проект по реализации аналога Docker на языке C++.

## Что реализовано:
- Изоляция имен хоста (UTS Namespace)
- Изоляция дерева процессов (PID Namespace)
- Изоляция файловой системы (Mount Namespace)
- Смена корня через `pivot_root`
- Написано с использованием ООП на C++20

## Как запустить:
1. Скачайте Alpine Mini RootFS и распакуйте в папку `rootfs/`.
2. Соберите проект:
   ```bash
   cmake -B build
   cmake --build build
3. sudo ./build/CContain <absolute path to rootfs> <absolute path to storage dir> [memory limit in bytes]

   - `rootfs_path` — required, path to the unpacked root filesystem.
   - `storage_path` — required, path used for the container's writable overlay/storage layer.
   - `memory_limit` — optional, memory limit in bytes enforced via cgroups. If omitted, no limit is applied.