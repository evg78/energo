# Комбайн для PocketBook 634 (Verse Pro)

Справочник сообщений ткацких станков, новости, погода в Навои, факты. Нативная программа InkView на C++.

- `src/` — программа: `ui.cpp` (отрисовка, главный экран, загрузка), `errors.cpp`, `news.cpp`, `weather.cpp`, `facts.cpp`, `settings.cpp`, `net.cpp`, `util.cpp`.
- `data/` — база сообщений (`errors.txt`, собирается `tools/errors.js` из репозитория rci02), факты, иконки.
- `sim/` — имитатор экрана книги для проверки на компьютере, `test/` — тестовый сервер и сценарии.
- `tools/build.sh arm` — сборка `build/kombain.app`. Нужны SDK PocketBook (github.com/pocketbook/SDK_6.3.0, ветка 6.5, SDK-B288) и собранные под ARM статические mbedTLS 3.6 и curl 8 (переменные `SDK`, `DEP`).

Обновление на книге: Настройки → Обновить программу. Для новой версии положите в корень ветки `kombain.app` и `kombain.txt` (версия, sha256, адрес, что нового), номер версии меняется в `src/ui.cpp` (`VER`).
