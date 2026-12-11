# caret-flag (Укротитель)

Сверхлёгкий нативный индикатор раскладки клавиатуры (`RU` / `EN`) возле текстового курсора (`I-beam`) для X11 (Openbox, i3, XFCE и др.).

- Размер бинарника: **~22 КБ**
- Нагрузка на CPU в покое: **0.0%**
- Сквозные клики мыши, прозрачность без рамки, частота отслеживания **60 FPS**.

## Установка (готовый бинарник x86_64)
```bash
install -Dm755 bin/caret-flag ~/.local/bin/caret-flag
install -Dm644 icons/us.png ~/.local/share/caret-flag/icons/us.png
install -Dm644 icons/ru.png ~/.local/share/caret-flag/icons/ru.png
```
Затем добавьте `~/.local/bin/caret-flag &` в автозапуск вашего оконного менеджера.
