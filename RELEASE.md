# Как выпустить релиз

Короткая инструкция: версия приложения хранится в **одном месте**, остальное
делает CI.

## Где живёт версия

`CMakeLists.txt`, строка проекта:

```cmake
project(Mathematics VERSION 1.0.0 LANGUAGES CXX)
```

Из неё CMake передаёт `MATH_VERSION` в приложение: версия видна в заголовке окна
и в правом нижнем углу статус-бара. CI читает ту же строку для тега релиза.

## Семантическое версионирование

- **MAJOR** — несовместимые изменения (ломается формат ввода, меняется смысл вкладок).
- **MINOR** — новая функциональность без поломок (например, новая последовательность).
- **PATCH** — исправления ошибок и мелочи оформления.

## Порядок выпуска

1. Поднять версию в `CMakeLists.txt` (`1.0.0` → `1.1.0` и т.п.).
2. В `CHANGELOG.md` перенести пункты из `[Unreleased]` в новую секцию
   `## [1.1.0] — ГГГГ-ММ-ДД` и обновить ссылки внизу файла.
3. Закоммитить и запушить в `main` (или `master`):

   ```bash
   git add CMakeLists.txt CHANGELOG.md
   git commit -m "release: v1.1.0"
   git push
   ```

4. Дождаться job **Build Mathematics**, затем job **Release** в GitHub Actions.
   Он скачает артефакты Windows/Linux, упакует их и создаст/обновит релиз
   `vX.Y.Z` с файлами:
   - `Mathematics-X.Y.Z-windows.zip` — exe + все DLL Qt (запускается без установки Qt);
   - `Mathematics-X.Y.Z-linux.zip` — бинарник и документация (нужен установленный Qt6).
5. Проверить страницу **Releases** и скачать архив, запустить.

### Повторный пуш с той же версией

Релиз `vX.Y.Z` будет **обновлён**, а архивы заменены. Это удобно для правок
«в тот же релиз», но не забывайте поднимать версию, если изменения значимые.

## Локальная проверка релизной сборки

Windows (PowerShell):

```powershell
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
windeployqt build/Release/Mathematics.exe
Compress-Archive -Path build/Release/* -DestinationPath Mathematics-windows.zip
```

Linux:

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j"$(nproc)"
tar -czf Mathematics-linux.tar.gz -C build Mathematics Readme.md CHANGELOG.md
```

## Ручной релиз через GitHub CLI (если CI недоступен)

```bash
gh release create v1.1.0 Mathematics-windows.zip Mathematics-linux.tar.gz \
  --title "Mathematics 1.1.0" \
  --notes-file CHANGELOG.md
```

## Чек-лист перед пушем

- [ ] версия в `CMakeLists.txt` обновлена;
- [ ] в `CHANGELOG.md` есть секция с этой версией и датой;
- [ ] локальная сборка проходит (`cmake --build build`);
- [ ] приложение запускается и показывает новую версию в статус-баре.
