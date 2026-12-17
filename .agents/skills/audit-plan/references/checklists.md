# Чеклисты, критерии решений и команды навыка audit-plan

---

## 1. Матрица фокусов раундов аудита

Повторный аудит не дублирует проверки предыдущего. Каждый раунд меняет угол анализа:

| Раунд | Главный фокус | Что детально проверяется |
|---|---|---|
| **Раунд 1** | **Предметная суть** | Формулы, знаки, размерности, предельные переходы, законы сохранения, соответствие первоисточнику (`refs/`), физическая непротиворечивость и верность анализа задачи. |
| **Раунд 2** | **Реализуемость** | Блоки «Было» против реального диска, уникальность фрагментов, свободные идентификаторы/label, порядок шагов, полнота покрытия ссылок, согласованность с инвариантами проекта и итоговыми выводами. |
| **Раунд 3** | **Инфраструктура** | Корректность ветки git и сверка базы (`git rev-list`), доступность файлов вне git (`refs/`), сборка по инструкции плана, воспроизводимость проб одной командой. |

### Правило завершения и количества раундов
1. **Любая находка 🔴 требует следующего раунда:** исправления, внесённые аудитом, обязаны быть перепроверены на следующем проходе.
2. **Раунд без 🔴 завершает цикл аудита**, за исключением планов, модифицирующих инструменты и конфигурации проекта (`.agents/`, `.agents/scripts/*.py`, `AGENTS.md`, `*/CMakeLists.txt`, `CMakePresets.json`). Такой план получает статус готовности ✅ **не раньше второго раунда**; в Раунде 1 при 0 находок ему выставляется `⚠️ Условно готов`, `Следующий раунд: нужен` (`audit.next-round: true`).
3. **Лимит раундов:** В автоматическом цикле выполняется максимум 3 раунда. Если после третьего раунда остаются открытые замечания 🔴, цикл останавливается с вердиктом ❌.

---

## 2. Разделение зон ответственности: Автофикс vs Решение автора

### А. Разрешено исправлять автоматически (Автофикс)

Аудитор вносит исправление в файл плана самостоятельно, если ответ однозначно следует из диска, git или математических тождеств:
1. **Механические расхождения:**
   - сдвиг номеров строк (обновить по диску);
   - несовпадение блока «Было» с текстом файла (заменить на точную подстроку из 3–5 строк);
   - синтаксис окружений LaTeX в блоке «Стало» (закрытие `\end{...}`, тире `~--`, точка в десятичных дробях);
   - исправление и резервирование новых label по схеме проекта (описательные метки в `reports/*.tex` и `plans-2027/*.tex`: `eq:<имя>`, `sec:<имя>`, `fig:<имя>`, `tab:<имя>`);
   - исправление ключей `\cite` по записям `biblio/*.bib`.
2. **Содержательные расхождения с доказанным решением:**
   - добавление пропущенных зависимостей между шагами;
   - добавление пропущенных файлов в заголовочный перечень шага;
   - актуализация чисел baseline по факту текущей сборки;
   - опечатки в знаках или коэффициентах формул – **только если ошибка доказана расчётом probe (sympy) или заверена статьёй-первоисточником**.

### Б. Категорически запрещено исправлять автоматически (Требует решения автора)

Аудитор **обязан** остановить автофикс и оформить пункт в разделе «Требует решения от пользователя» (с пометкой «блокирует: да» для 🔴):
1. **Подмена причины:** план пытается устранить проявление ошибки (число в тексте), не затрагивая первопричину (дефект вывода в формуле).
2. **Ключевые результаты и выводы:** любое изменение формулировок ключевых научных положений, аннотации или итоговых выводов проекта.
3. **Спорная физика и математика:** альтернативные математические модели, предельные случаи с неоднозначной интерпретацией, допущения без явного обоснования.
4. **Выбор вариантов реализации:** если отвергнутый в плане вариант выглядит предпочтительнее или упущен очевидный альтернативный путь.
5. **Отставание базовой ветки `<base>`:** расхождение рабочего состояния репозитория и базовой ветки плана `<base>` (текущая активная ветка).
6. **Текст без первоисточника:** добавление смыслового научного фрагмента, отсутствующего в публикациях авторов или заметках vault.

---

## 3. Команды живого прогона и валидации окружения

Команды выполняются из корня репозитория `<КОРЕНЬ>` в среде PowerShell.

### Быстрый уровень (Стиль C++, скрипты, LaTeX и дубли ID)
```powershell
# Статический контроль C++20-правил cpp-style (целевые файлы на baseline, diff в worktree или симуляция в _work/)
python .agents/scripts/check_cpp_style.py <целевые_файлы>
python .agents/scripts/check_cpp_style.py _work/YYYY-MM-DD_sim.hpp

# Проверка синтаксиса Python-скриптов и встроенных тестов инструментов (при наличии)
python -m py_compile (Get-ChildItem ".agents/scripts/*.py").FullName
python .agents/skills/audit-plan/scripts/check_plan_integrity.py --test-suite
pytest .agents/skills/issue/tests/test_issue_helper.py

# Проверка LaTeX-документов (при затрагивании reports/ или plans-2027/)
python .agents/scripts/text_check.py reports/<файл>.tex
python .agents/scripts/text_check.py plans-2027/*.tex
python .agents/scripts/check_tex.py reports/<файл>.tex --allow-unused-labels --allow-uncited-bib
python .agents/scripts/check_tex.py plans-2027 --allow-unused-labels --allow-uncited-bib

# Проверка дублей ID в реестрах vault (табличные строки и исторические заголовки)
Select-String -Path "vault/roadmap/*.md" -Pattern '^(?:\|\s*`?|###\s+)(BUG|DEBT|FEAT|VAL|TOOL|RES)-\d+' | ForEach-Object { [regex]::Match($_.Line, '(BUG|DEBT|FEAT|VAL|TOOL|RES)-\d+').Value } | Group-Object | Where-Object Count -gt 1
```

### Полный уровень (Сборка и тесты в Release и Debug)
```powershell
# Сборка бинарников и прогон тестов проекта (строго последовательно, без ctest -j)
cmake --preset default
cmake --build --preset release
cmake --build --preset debug
cmake -B build_tests -S tests -G "Visual Studio 17 2022"
cmake --build build_tests --config Release
ctest --test-dir build_tests -C Release --output-on-failure
cmake --build build_tests --config Debug
ctest --test-dir build_tests -C Debug --output-on-failure
```

### Сверка предупреждений компилятора (0 новых предупреждений MSVC вне deps/eigen и Catch2)
```powershell
# Отдельно проверяется код возврата сборки и фильтруются предупреждения вне внешних deps/eigen и Catch2
$buildOut = cmake --build --preset release 2>&1
if ($LASTEXITCODE -ne 0) { $buildOut | Select-Object -Last 30; throw "Build failed" }
$buildOut | Select-String -Pattern "warning (C|LNK)[0-9]" | Where-Object { $_.Line -notmatch "deps\\eigen|deps/eigen|catch2" }
```

### Верификация Git-базы по факту
```powershell
# Проверка текущей активной ветки
git rev-parse --abbrev-ref HEAD

# Сверка базовой ветки <base> с рабочей линией (проверка отставания)
git rev-list --left-right --count <base>...<рабочая-ветка>

# Проверка наличия затронутых файлов в коммитах <base>
git log -1 --format="%h %cs" <base> -- <файлы-плана>
```

### Правила скриптов-проб (Probes)
- Пробы для аналитической проверки формул (sympy) и численных расчётов создаются исключительно в каталоге `vault/issues/<id-lowercase>/probes/`.
- Имя файла отражает суть проверки: `probe_<id>_step<M>_<кратко>.py`.
- Кодировка файлов – строго UTF-8 без BOM.
- Скрипт обязан возвращать однозначный результат (`ASSERT OK`, вычисленное значение или невязку) и выполняться автономно без внешних сетевых зависимостей.

---

## 4. Специфика PowerShell 5.1 и GitHub CLI

При публикации и обновлении комментариев аудита в GitHub Issue необходимо строго следовать проверенным шаблонам команд:

### Настройка пути окружения (при необходимости)
```powershell
$env:Path = [System.Environment]::GetEnvironmentVariable("Path","Machine") + ";" + [System.Environment]::GetEnvironmentVariable("Path","User")
```

### Поиск и обновление существующего комментария `## Аудит плана`
В PowerShell 5.1 флаг `--jq` с кавычками даёт сбой синтаксиса. Используется обработка через переменную `$c`:

```powershell
# 1. Получение массива комментариев через промежуточную переменную (ArturSalamatin/Injector)
$c = gh api "repos/ArturSalamatin/Injector/issues/<N>/comments?per_page=100" | ConvertFrom-Json
if ($LASTEXITCODE -ne 0) { throw "gh api comments failed" }

# 2. Поиск последнего ID комментария аудита (Select-Object -Last 1 защищает от массива при дубле)
$commentId = ($c | Where-Object { $_.body.StartsWith('## Аудит плана') } | Select-Object -Last 1).id

# 3. Если комментарий найден - обновление через PATCH, иначе создание нового:
if ($commentId) {
    gh api "repos/ArturSalamatin/Injector/issues/comments/$commentId" -X PATCH -F body=@"vault/issues/<id-lowercase>/04-comment-audit.md"
} else {
    gh issue comment <N> --repo ArturSalamatin/Injector --body-file "vault/issues/<id-lowercase>/04-comment-audit.md"
}
if ($LASTEXITCODE -ne 0) { throw "gh comment publish/update failed" }
```

### Управление меткой `needs-rework`
```powershell
# При вердикте ❌ - создать метку в репозитории (если отсутствует) и выставить её на тикет
$hasRepoLabel = gh label list --repo ArturSalamatin/Injector --search "needs-rework" --json name | ConvertFrom-Json | Where-Object { $_.name -eq "needs-rework" }
if (-not $hasRepoLabel) {
    gh label create "needs-rework" --repo ArturSalamatin/Injector --color "b60205" --description "План требует доработки после аудита"
}
gh issue edit <N> --repo ArturSalamatin/Injector --add-label "needs-rework"

# При вердикте ✅ или ⚠️ - снять метку доработки, только если она установлена на тикете
$issueLabels = (gh issue view <N> --repo ArturSalamatin/Injector --json labels | ConvertFrom-Json).labels.name
if ($issueLabels -contains "needs-rework") {
    gh issue edit <N> --repo ArturSalamatin/Injector --remove-label "needs-rework"
}
```

---

## 5. Протокол экономии токенов при аудите

1. **Однократное чтение плана:** План читается от начала до конца ровно один раз на Фазе 1. Свои последующие правки аудитор проверяет адресным Grep характерной подстроки, не считывая весь файл заново.
2. **Адресное чтение крупных файлов:** Запрещено считывать многостраничные файлы кода или документов целиком. Сначала выполняется поиск по ключевому слову/символу/формуле (`Select-String` / Grep), затем чтение целевого окна строк (30–50 строк).
3. **Неизменяемые документы:** Регламенты, скрипты и файлы шаблонов, не изменяемые планом, читаются исключительно по фрагментам, на которые есть прямая ссылка.
4. **Пакетные вызовы:** Независимые проверки состояния файлов, Grep и команды PowerShell объединяются в один вызов инструментов.
