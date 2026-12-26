# Note Templates in English (review-paper)

> Used only for foreign (English and other non-Russian) papers. Conditional facet sub-blocks (`review`, `monograph`/`chapter`, `preprint`, `method`, `analytical`, `theorem`, `numerical`, `experimental`, `biomechanical`) live in [templates-facets.md](./templates-facets.md). Registries, BibTeX (all 6 types), glossary, and `meta.txt`: [templates.md](./templates.md).

## 1. Expanded Note (EN)

### 1.2. Expanded Note Template in English (for foreign papers)

File name: `vault/knowledge/literature/Author Year – short topic in English.md`  
*(En-dash "–" (U+2013) is used consistently in the filename, H1 header, wiki-links, and body text).*  
*(Правило Случая 2 – Повышение: если повышается ранее созданная краткая заметка с русским именем файла, имя файла и заголовок H1 сохраняются неизменными, а тело заметки пишется на английском языке).*

```markdown
---
author: Full Author Names
year: YYYY
title: "Full title of the paper in original language"
journal: "Journal Name"
volume: "volume number"
issue: "issue number"
pages: "pages from–to"
article: "article number (if applicable)"
doi: "10.xxxx/xxxxx"
tags: [literature, <thematic-tags>]
date: YYYY-MM-DD
status: расширенная
topic: "<topic section>"
read: 1–N of N
source_type: article # optional; profiles in checklists.md §2.1
doc_type: article # article | review | chapter | monograph | thesis | method | preprint (aliases: original -> article, experimental -> article + study_mode: [experimental])
study_mode: [analytical, numerical] # optional, STRICTLY SINGLE-LINE: analytical, theorem, numerical, experimental, biomechanical
read_sections: "Ch. 1–3, pp. 1–48" # optional, for monograph / chapter (omit when unused)
peer_reviewed: true # optional; set false for preprint
page_offset: 0 # journal_page = pdf_page + page_offset (optional, omit when 0)
---

# Author Year – short topic in English

**Authors.** Full title of the paper. *Journal*, Year, Vol. N, No. M, Pp. a–b. DOI: 10.xxxx/xxxxx.

Introductory sentence: context of the study, system under investigation, principal conclusion.

## Problem

Mathematical and physical formulation: domain geometry, governing equations, physical assumptions, boundary and initial conditions.

*(Add conditional `doc_type`/`study_mode` sub-blocks only when applicable from [templates-facets.md](./templates-facets.md).)*

## Method

Solution approach (analytical, asymptotic, numerical scheme, or experimental/measurement setup), key equations with exact equation numbers (`eq. N`) and `[PDF p. N]` anchors (or `[p. N / J. M]` when `page_offset != 0`). **Do not leave bare `eq. N, M, ...` lists (`[WARN_BARE_EQ_LIST]`):** pair every cited equation with its formula or a one-line statement of its meaning. For equations directly comparable to project models, include an equation card (explicit formula, sign convention, limiting transition check, and epistemic tag).

## Results

Quantitative findings with `[PDF p. N]` anchors, dimensionless parameter ranges, `TABLE` and quantitative `FIG.` data (from `inventory.md`), critical thresholds and regimes, comparison with benchmark models or experiments.

## Model Parameters

(Fill in if the paper reports physical properties, experimental conditions, or dimensionless parameter sets. Remove this section if the paper is purely qualitative without numerical parameter sets).

| Parameter | Symbol in paper | Value | Units | Project notation | Note |
|---|---|---|---|---|---|
| | | | | | |

### Parameter Envelope
| Parameter | Verified range (numerical / experimental) | Asymptotic assumption | Extrapolation risk |
|---|---|---|---|
| | | | |

## Remarks

Critical analysis: validity range of approximations, neglected effects, linear vs nonlinear regime, boundary effects, applicability to project models.

(For stability, dynamical regime, and experimental papers – mandatory analysis of regime transition and reduction artifacts):
1. **Regime Transition Mechanism:** physical/mathematical driver of the transition and key control parameters.
2. **Model Reduction and Boundary-Condition Artifacts:** potential bias from omitted terms, idealized boundary conditions, finite domain length, or dimensionality reduction.

### Original typos, sign discrepancies, and notation collisions
(Document equation typos, sign-convention discrepancies, and internal symbol collisions with `[PDF p. N]` anchors, plus notation/normalization collisions with `glossary.md` and `.agents/project/models-and-notation.md`; if none are found after checking key equations, state that explicitly).

## Coverage

| Source element | Range / list in `inventory.md` | Status in note |
|---|---|---|
| Pages | 1–N | read / selected chapters (`read_sections`) |
| Tables (`TABLE`) | ... | covered / not applicable |
| Appendices (`APPENDIX`) | ... | covered / absent |
| Quantitative figures (`FIG.`) | ... | covered / absent |

## Excluded references

| Reference from bibliography | Exclusion reason (`checklists.md` §1) |
|---|---|
| | |

## Relevance to Project

Direct significance for project modules (`LowCompressible`, `GasProducer`, `Injector/`), tasks in `plans-2027/`, and validation cases (`VAL`). Links to the project context map (`.agents/project/models-and-notation.md`, `vault/atlas/`) and `vault/00-home/текущие приоритеты.md`.

### Transfer Table
| Paper Assumption | Implementation in project models | Discrepancy Impact: sign / order / regime |
|---|---|---|
| | | |

- **Relation to Project Direction:** *(one bullet per genuinely affected direction from the project priorities registry; strictly in Russian, single verb)*
  - Направление N: подтверждает / уточняет / ставит под вопрос – <конкретный механизм, экспериментальные данные или уравнения с опорой на данные статьи>.

## Cited in

- [[link to referencing vault note]]

## References

- [[link to cited vault note]]

## See also

- [[link to related paper without direct citation]]
```

---

## 2. Brief Note (EN)

### 2.2. Brief Note Template in English (for foreign cited papers)

File name: `vault/knowledge/literature/Author Year – short topic in English.md`

```markdown
---
author: Full Author Names
year: YYYY
title: "Full title of the paper in original language"
journal: "Journal / Book Title"
tags: [literature, <thematic-tags>]
date: YYYY-MM-DD
status: краткая (из контекста)
source: citation context
topic: "<topic section>"
# title_verified: false  # set when article title is omitted in the citing bibliography (e.g., APS/RMP)
---

# Author Year – short topic in English

> [!warning] Note compiled from citation context, not the original source.

**Authors.** Full title of the paper. *Journal*, year, volume, pages.

## Abstract

(2–3 sentences: what the paper addresses – strictly based on citation context from the reviewed paper. Do not extrapolate).

## Relevance to Project

(1–2 sentences: specific theoretical method, data, or application relevance to project models and planned papers. Specify topic section).

## Cited in

- [[link to reviewed paper]]

## References
```
