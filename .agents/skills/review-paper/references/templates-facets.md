# Условные фасетные подблоки шаблонов (review-paper)

> **Не читать для обычной `article` без перечисленных фасетов.** Загружать только нужный заголовок `##` / `###` по заданным `doc_type` и `study_mode`.

## 1. Русскоязычные подблоки (`templates-ru.md`)

### Для `## Задача`

(Для экспериментальных и эмпирических работ – обязательный блок условий и матрицы опытов):
### Экспериментальные условия и матрица опытов
- **Фиксированные параметры отдельного опыта:** геометрия установки/образца/канала, ориентация относительно внешних полей, свойства рабочих сред/материалов, метод регистрации и погрешность прибора.
- **Межопытное варьирование параметров (серии опытов):**
  - управляющие безразмерные критерии и характерные масштабы;
  - входные нагрузки, потоки, концентрации или скорости;
  - геометрические параметры и свойства среды/материала;
  - диапазон режимов и условия повторяемости.

(Условные подблоки `###` – включать СТРОГО те, что соответствуют `doc_type` и `study_mode` работы; не оставлять пустых секций):
- *(Только при `doc_type: monograph` или `chapter`)*: краткое оглавление ключевых разделов и ссылка на поле `read_sections`.
- *(Только при `doc_type: preprint`)*: явное предупреждение `> [!warning] Препринт (peer_reviewed: false) – рецензирование не пройдено.`
- *(Только при `doc_type: method`)*: разрешение, калибровка, артефакты реконструкции, применимость к объекту (без навязанных уравнений, отсутствующих в статье).
- *(Только при `study_mode: [biomechanical]`)*: дополняет блок `### Экспериментальные условия и матрица опытов` – объект/вид, выборка $n$, характерные размеры и биологическая дисперсия (отдельно от приборной погрешности).
- *(Только при `study_mode: [experimental]`)*: дополняет блок `### Экспериментальные условия и матрица опытов` – погрешности измерений, число повторов, разделение стационарных параметров и серий.

(Только при `doc_type: review` – для коротких статей эти три подсекции опускаются):
### Матрица разделов
| Раздел | Ключевые eq. | Движущая сила / режим | Применимость к моделям проекта |
|---|---|---|---|
| | | | |

### Явно исключённые темы
(Темы, вынесенные авторами за рамки обзора или адресованные другим обзорам `[PDF p. N]`).

### Открытые проблемы и направления
(Нерешённые задачи из `Conclusions` / `Concluding Remarks` с якорями `[PDF p. N]` или `[p. N / J. M]`).

### Для `## Метод`

*(Условные подблоки `###` – включать только при соответствующей грани `study_mode`)*:
- **`analytical`:** иерархия малых параметров, порядок отбрасываемых членов, предельные переходы `[PDF p. N]`.
- **`theorem`:** формулировка теорем/лемм, гипотезы, допустимые краевые условия, контрпримеры `[PDF p. N]`.
- **`numerical`:** дискретизация, сетка/шаг, критерий сходимости, обработка сингулярностей, верификация `[PDF p. N]`.

## 2. English sub-blocks (`templates-en.md`)

### For `## Problem`

(For experimental and empirical papers – mandatory experimental conditions block):
### Experimental Conditions and Run Matrix
- **Stationary conditions within individual runs:** setup/sample/domain geometry, orientation relative to external fields, material/fluid properties, measurement technique and instrumental uncertainty.
- **Between-run parameter variations (experimental series):**
  - governing dimensionless groups and characteristic scales;
  - input fluxes, loads, concentrations, or velocities;
  - geometric parameters and material/fluid properties;
  - regime bounds and repeatability conditions.

(Conditional `###` subblocks – include STRICTLY those matching `doc_type` and `study_mode`; omit unused blocks):
- *(Only for `doc_type: monograph` or `chapter`)*: outline of key sections and reference to `read_sections`.
- *(Only for `doc_type: preprint`)*: explicit warning `> [!warning] Preprint (peer_reviewed: false) – not peer-reviewed.`
- *(Only for `doc_type: method`)*: resolution, calibration, reconstruction artifacts, target applicability (do not force equations absent from the paper).
- *(Only for `study_mode: [biomechanical]`)*: extends `### Experimental Conditions and Run Matrix` – taxon/species, sample size $n$, anatomical dimensions, and biological dispersion (separate from instrumental uncertainty).
- *(Only for `study_mode: [experimental]`)*: extends `### Experimental Conditions and Run Matrix` – measurement uncertainties, replicates, and separation of stationary parameters vs experimental series.

(Strictly for `doc_type: review` – omit these three subsections for short articles):
### Section Map
| Section | Key eq. | Driving force / regime | Applicability to project models |
|---|---|---|---|
| | | | |

### Explicitly Excluded Topics
(Topics explicitly deferred by the authors to other reviews or outside the review scope `[PDF p. N]`).

### Open Problems / Future Directions
(Open questions and future directions from `Conclusions` / `Concluding Remarks`, with `[PDF p. N]` or `[p. N / J. M]` anchors).

### For `## Method`

*(Conditional `###` subblocks – include only for matching `study_mode` facets)*:
- **`analytical`:** hierarchy of small parameters, order of neglected terms, limiting transitions `[PDF p. N]`.
- **`theorem`:** statements of theorems/lemmas, hypotheses, admissible boundary conditions, counterexamples `[PDF p. N]`.
- **`numerical`:** discretization, grid/step, convergence criterion, singularity handling, verification `[PDF p. N]`.
