# Лингвистический аудит англоязычных рукописей (Раздел A)

Этот файл содержит правила детальной языковой вычитки и аудита стиля для англоязычных рукописей (в `Submissions/<year>/<slug>/`).
Каждое замечание сопровождается точной цитатой с адресом `файл:строка` и готовой заменой в формате `Было` $\to$ `Стало`.

> [!IMPORTANT]
> **Категорический запрет фразы «needs language editing»:**  
> Рецензенту категорически запрещено выставлять абстрактные вердикты вроде «the manuscript requires language polishing», «needs proofreading by a native speaker» или «rephrase this sentence». Если фраза дефектна, рецензент обязан вскрыть конкретный грамматический или идиоматический изъян и дать готовое исправленное предложение целиком.

---

## 1. Официальные переводные издания российских журналов

При цитировании отечественных первоисточников соискателя и коллег в англоязычных статьях **категорически запрещено оставлять транслитерированные или непереведенные русские библиографические описания** без международного DOI. Следует указывать официальные переводные версии журналов:

| Журнал в РФ | Официальное англоязычное издание | Общепринятое сокращение |
|---|---|---|
| **Теоретические основы химической технологии (ТОХТ)** | *Theoretical Foundations of Chemical Engineering* | Theor. Found. Chem. Eng. (TFCE) |
| **Известия РАН. Механика жидкости и газа (МЖГ)** | *Fluid Dynamics* | Fluid Dyn. |
| **Журнал физической химии (ЖФХ)** | *Russian Journal of Physical Chemistry A* | Russ. J. Phys. Chem. A (RJPC) |
| **Инженерно-физический журнал (ИФЖ)** | *Journal of Engineering Physics and Thermophysics* | J. Eng. Phys. Thermophys. (JEPT) |
| **Прикладная механика и техническая физика (ПМТФ)** | *Journal of Applied Mechanics and Technical Physics* | J. Appl. Mech. Tech. Phys. (JAMTP) |
| **Коллоидный журнал** | *Colloid Journal* | Colloid J. |

*Требование:* Для всех цитируемых статей соискателя в `biblio/author.bib` и `biblio/external.bib` должны быть прописаны англоязычные названия переводных версий и их официальные DOI издательства Springer/Pleiades.

---

## 2. A.1. Кальки с русского и псевдоинтернационализмы (межъязыковая омонимия)

Главный дефект русскоязычного автора – грамматически правильные предложения, построенные по синтаксической схеме русской речи.

### Строй фразы
- Отглагольное существительное в роли подлежащего с пустым глаголом:  
  *Плохо:* `The optimization of the sequence is performed.` $\to$ *Хорошо:* `The sequence is optimized.`
- Безличный оборот вместо прямого называния результата:  
  *Плохо:* `It was obtained that the yield decreases.` $\to$ *Хорошо:* `The yield decreases.` или `The calculations show that the yield decreases.`
- Вводная конструкция, откладывающая смысл в хвост:  
  *Плохо:* `It should be noted that the bed is polydisperse.` $\to$ *Хорошо:* `The bed is polydisperse.`

### Таблица типичных калек научного стиля

| Калька с русского | Нормативный английский вариант |
|---|---|
| `the considered problem` | `the problem considered here`, `this problem` |
| `the obtained results` | `the results obtained`, `the present results` |
| `in the work [X] it was proposed` | `Author [X] proposed`, `In [X], a method was proposed` |
| `basing on`, `on the basis of` | `based on`, `from` |
| `is carried out`, `is performed`, `is realized` | глагол действия: `is computed`, `is extracted`, `is integrated` |
| `X is a limiting factor for Y` | `X limits Y` |
| `allows to reduce` | `makes it possible to reduce`, `enables reduction of`, `reduces` |
| `during 1000 iterations` | `over 1,000 iterations` |
| `dependence of X on Y` | `X as a function of Y`, `dependence of X on Y` |
| `characteristic values` | `typical values` (если речь не о характерных масштабах задачи) |
| `as is seen from Fig. 3` | `Fig. 3 shows that`, `as shown in Fig. 3` |
| `It should be noted that`, `In this connection` | снять вводную фразу или начать прямо с подлежащего |
| `the so-called X` | `known as X`, либо просто `X` (`so-called` несет пренебрежительный оттенок) |

### Псевдоинтернационализмы (межъязыковая омонимия)

| Слово в тексте | Ошибочно в значении | Нормативный перевод |
|---|---|---|
| **actual** | актуальный | `current`, `relevant` (*actual* означает «фактический, действительный») |
| **realize** | реализовать (алгоритм) | `implement`, `carry out` (*realize* означает «осознавать») |
| **scheme** | схема/метод | `approach`, `procedure`, `flowchart` (*scheme* в англ. часто «махинация») |
| **control points** | контрольные точки | `checkpoints`, `reference points` |
| **exploitation** | эксплуатация установки | `operation` |
| **perspectives** | перспективы работы | `future work`, `outlook` |
| **conception** | концепция | `concept` |
| **the given** | данный (метод) | `this`, `the proposed` |
| **concrete** | конкретный | `specific`, `particular` (*concrete* ассоциируется с бетоном) |
| **decision of problem** | решение задачи | `solution of the problem` |
| **task** | краевая задача | `problem` (boundary-value problem, inverse problem) |
| **regime** | гидродинамический режим | `regime`, `mode` (для режимов течения – `flow regime`, для работы – `operation mode`) |

---

## 3. A.2. Артикли (Articles)

Проверяется каждая именная группа подряд. Рецензент выявляет:
- **Исчисляемые в единственном числе:** существительное не может стоять голым без детерминатива:  
  *Ошибка:* `solvent flows through bed` $\to$ *Норма:* `the solvent flows through the bed`.
- **Определенный артикль `the`:** ставится при единственности объекта в контексте, ссылке на ранее упомянутый объект или уточнении `of`-оборотом: `the yield of extract`, `the solution of Eq. (1)`. Также обязателен при превосходных степенях и порядковых числительных (`the first stage`).
- **Нулевой артикль:**
  - Родовое множественное число: `Particles are approximated by spheres` (частицы вообще, а не конкретная выборка).
  - Неисчисляемые субстанции и понятия: `supercritical carbon dioxide`, `diffusion`, `momentum transfer`.
  - Названия методов и дисциплин: `asymptotic analysis`, `linear stability theory` (но: `the asymptotic solution`).
  - Объекты с собственным номером: `Table 2`, `Section 3`, `Eq. (4)`, `run 12`.
- **Типичные ошибки русскоязычных авторов:**
  - `The` перед родовым множественным числом (`The films are unstable` о тонких плёнках вообще).
  - Пропуск `the` перед существительным с `of`-оборотом.
  - `a` перед неисчисляемыми существительными (`a research`, `an information`).
  - `The` перед аббревиатурой метода: `The SFE is widely used` $\to$ `SFE is widely used`.

---

## 4. A.3. Залог и время (Voice and Tense)

- **Полный запрет первого лица:** слова `we`, `us`, `our`, `the authors`, `this work of ours` **запрещены во всех разделах рукописи**, включая введение и заключение.
  - Действия автора передаются страдательным залогом в прошедшем времени: `the parameter was chosen`, `calculations were performed`.
  - Либо через предметное подлежащее: `This paper formulates...`, `Section 4 describes...`, `Fig. 2 demonstrates...`.
  - *Исключение:* в длинных математических выкладках допустимы стандартные связки `let us define` или `we obtain`, однако предпочтительнее безличные формы: `substituting (2) into (3) yields...`, `integration gives...`.
- **Времена глаголов:**
  - Экспериментальные действия и расчетные шаги – прошедшее время (Past Simple): `five runs were performed`, `the flow rate was maintained at 0.5 kg/h`.
  - Свойства моделей, физические законы, уравнения, таблицы и рисунки – настоящее время (Present Simple): `Eq. (5) describes`, `Fig. 3 shows`, `the model accounts for axial dispersion`.
  - Описание предшествующих работ – прошедшее время (`Kulachenko (2023) developed...`), общее состояние области – Present Perfect (`several studies have focused on...`).
  - **Смешение времен в одном абзаце** при описании результатов – грубое нарушение.

---

## 5. A.4. Синтаксис и читаемость

- **Длина предложений:** норма $\le 25$ слов. Предложения длиннее 35 слов подлежат расчленению на два самостоятельных.
- **Цепочки существительных (Noun Stacks):** не более трех существительных подряд. При 4+ цепочка разрывается предлогами:  
  *Плохо:* `particle oil diffusion coefficient estimation` $\to$ *Норма:* `estimation of the oil diffusion coefficient in particles`.
- **Висячие деепричастные обороты (Dangling Participles):** подлежащее причастного оборота обязано совпадать с подлежащим предложения:  
  *Ошибка:* `Solving the equation numerically, the concentration profile was obtained.`  
  *Норма:* `Solving the equation numerically, one obtains the concentration profile.` или `The numerical solution of the equation yields the concentration profile.`
- **Предлог перед `which`:** конструкции `in which`, `by which`, `with which`, `through which` заменяются именными группами, причастиями или где уместно `where`:  
  *Плохо:* `the rate with which oil is extracted` $\to$ *Норма:* `the rate of oil extraction`.
- **Однокоренные слова:** недопустим повтор однокоренных слов в пределах одного предложения:  
  *Плохо:* `the solvent dissolves the solute` $\to$ *Норма:* `the fluid dissolves the target component`.
- **Размытые местоимения `this`, `it`, `which`:** голые `This shows...`, `It demonstrates...` заменяются полным существительным: `This behavior shows...`, `This discrepancy indicates...`.
- **Вставные конструкции:** не более одной в предложении (скобки или пара средних тире).
- **Связки (Transitions):** `Thus`, `Therefore`, `Hence`, `However`, `Moreover`, `Furthermore` используются не чаще 1 раза на 15 предложений. Повтор `Moreover` в начале двух соседних абзацев – стилистический брак.
- **Символ или число в начале предложения:** предложение не может начинаться с цифры (`15 runs were performed` $\to$ `Fifteen runs...`) или математического символа (`$\alpha$ denotes...` $\to$ `The parameter $\alpha$ denotes...`).

---

## 6. A.5. Связность и тематические предложения (Topic Sentences)

- **Тематическое предложение (Topic Sentence):** каждый абзац обязан начинаться с предложения, формулирующего его главный тезис. Чтение только первых предложений абзацев должно давать связный конспект раздела.
- **Запрет пустых анонсов разделов:** разделы не должны начинаться фразами вида `This section describes the mathematical model...` или `In this section, we present...`. Текст сразу начинается с постановки задачи.
- **Понятие до определения:** запрещено использовать физический параметр или понятие раньше, чем оно введено и строго определено.

---

## 7. A.6. Синтаксис математических выкладок и подводок к формулам (Equation Lead-ins)

Выносные математические формулы являются неотъемлемой синтаксической частью окружающего текста, а не изолированными блоками.

- **Правило грамматического продолжения предложения (Formula Continuation Rule, стыки `текст -> формула -> текст`):**
  1. *Вход в формулу (`текст -> формула`):* если вводный текст заканчивается переходным глаголом или глаголом-связкой (`yields`, `gives`, `becomes`, `leads to`, `satisfies`, `reads`), **двоеточие перед выносной формулой категорически запрещено**:
     *Плохо:* `Substituting (1) into (2) yields:` $\to$ *Норма:* `Substituting (1) into (2) yields`
     *Плохо:* `The linearized condition becomes:` $\to$ *Норма:* `The linearized condition becomes`
     Двоеточие допустимо только после грамматически завершенного предложения с существительным: `The governing equations take the following form:` или `We consider the boundary-value problem:`.
  2. *Выход из формулы (`формула -> текст`):* финальный знак препинания в конце математического окружения (перед `\label{...}`, `\end{equation}`, `\end{align}`, а во вложенных блоках `aligned`/`gathered`/`cases` – перед `\end{aligned}` и т.д.) обязан согласовываться с началом следующего текста:
     - перед новым предложением с прописной буквы, новым абзацем или заголовком секции ставится точка `.` (или `\ldots` при завершении ряда); запятая `,` или точка с запятой `;` перед новым предложением запрещены;
     - перед продолжением того же предложения со строчной буквы (`where`, `with`, `which`, `and`, `whenever`) точка `.` запрещена – ставится запятая `,` (или знак опускается, если формула служит членом предложения без обособления).
- **Разграничение шагов выкладки и понятий модели:**
  Алгебраические манипуляции (подстановка, интегрирование, дифференцирование) не могут «вводить» или «определять» физические параметры:
  *Ошибка:* `Substituting (1) into (2) introduces parameter B:`
  *Норма:* `Substituting (1) into (2) yields the continuity equation` (а введение параметра формулируется концептуально: `The non-dimensionalization introduces the aspect ratio parameter B`).
- **Предложное управление математических операций:**
  `substitute X into Y` (не `in`), `equation for u` (не `on`), `dependence on` (не `from`), `integrate with respect to` / `over` (не `by`, кроме `integration by parts`), `proportional to` (не `with`), `divide X by Y` (не `on`).

---

## 8. A.7. Регистр, академический тон и термины

- **Запрет субъективных усилителей (Boosters):** слова `significantly`, `dramatically`, `remarkably`, `substantially`, `clearly`, `obviously` запрещены без точных численных данных. Слово `significant` в англоязычной научной литературе зарезервировано для статистической значимости ($p < 0.05$).
- **Антропоморфизм:** уравнения и алгоритмы не «хотят» и не «пытаются»:  
  *Плохо:* `the algorithm tries to minimize the error` $\to$ *Норма:* `the algorithm minimizes the error`.
- **Смягчения (Hedging):** устранять двойные смягчения (`may possibly`, `could potentially` $\to$ `can`).
- **Разговорный регистр:** запрещены фразовые глаголы (`look into` $\to$ `investigate`, `bring about` $\to$ `cause`, `point out` $\to$ `indicate`), сокращения (`don't`, `it's`), обороты `a lot of`, `get`, `the bulk of`.
- **Американская орфография:** строгое единообразие по Webster: суффиксы `-ize` (optimize), `-or` (behavior), `-yze` (analyze), `modeling`.
- **Дефисы в составных определениях:**  
  Перед существительным: `two-scale model`, `particle-size distribution`, `steady-state solution`.  
  В предикативной позиции дефис снимается: `the model has two scales`, `the flow is steady state`. После наречий на `-ly` дефис не ставится: `spatially distributed parameters`.

---

## 9. A.8. Числа, единицы измерения и типографика LaTeX

- **Десятичный разделитель:** строго точка: `0.5`, `12.4%`. Запятая – разделитель тысяч: `1,000`, `15,200`.
- **Знак процента:** строго экранируется в LaTeX: `12.5\%`. Неэкранированный `%` превращает хвост строки в комментарий и выбрасывает данные из PDF! Это [БЛОК].
- **Тире в английском тексте:** в LaTeX используется исключительно среднее тире `--` (`en-dash`): `5--16 runs`. Длинное тире `---` запрещено. При выделении вводных конструкций среднее тире отбивается пробелами: `word -- word`.
- **Кавычки:** в LaTeX набираются через `\enquote{}` или ``...'' (не прямые `"..."`).
- **Серийная запятая (Oxford Comma):** перед союзом `and` в перечислении из 3+ элементов: `extraction, separation, and collection`.

---

## 10. A.9. Категориальная и масштабная однородность качественных сравнений

При редакторской правке и формулировании допущений моделей категорически запрещается нарушать размерную и масштабную однородность сравниваемых понятий. Локальная замена запрещенного термина без пересмотра строя фразы порождает грубые смысловые дефекты.

1. **Категориальная размерность:** свойства времени сопоставляются только со временем, скорости – только со скоростями.
2. **Физический масштаб:** явления микромасштаба (локального уровня) не сопоставляются напрямую с явлениями макромасштаба (системы в целом) без обоснования через безразмерные комплексы подобия.

| Дефектная конструкция | Нормативный вариант | Принцип исправления |
|---|---|---|
| `transit is instantaneous compared with the retreat rate` | `transit is instantaneous on the time scale of front propagation` | Сопоставление времени со шкалой времени |
| `diffusion is rapid compared with convective velocity` | `the diffusion time is much shorter than the residence time` | Сопоставление характерных времен |

---

## 11. Запуск анализатора `check_en.py`

Перед рецензированием запускается скрипт:
```powershell
python .agents/scripts/check_en.py <tex_root> [--apa] [--abstract-words N] [--keywords N]
```
- Если скрипт завершается с кодом `1`, это означает обнаружение дефектов в блоке «ПРОБЛЕМЫ» (кириллица в тексте, неэкранированные `%`, превышение лимитов аннотации). Это штатный сигнал дефектов, требующий ручного разбора.
- Каждая механическая находка скрипта (однокоренные слова, длинные предложения, `which` с предлогами) проверяется рецензентом по смыслу контекста. В отчет включаются только верифицированные замечания с готовой заменой `Было` $\to$ `Стало`.
