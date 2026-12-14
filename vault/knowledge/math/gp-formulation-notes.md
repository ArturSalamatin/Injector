---
tags: [math, gp, formulation, conventions]
date: 2026-04-30
---

# GasProducer — математическая постановка (итог)

Документ: `reports/gp_formulation.tex` (22 стр., xelatex, Times New Roman 14pt).
Статус: **готов**, передаётся заказчику.

---

## Ключевые отличия от LowCompressible

| Аспект | LowCompressible | GasProducer |
|---|---|---|
| Уравнение давления | Линейное (пьезопроводность) | Нелинейное (Ньютон) |
| Уравнение состояния | $\rho = \rho_0(1+c_f\Delta P)$ | $P = Z(P,T)\rho RT$ |
| Свойства флюида | Постоянные | Табличные: $Z(P,T)$, $\mu(P,T)$, $c_p(P,T)$ |
| Контроли | RFP, BHP, BHR | RFP, BHP, BHR, **THP** |
| ГУ на скважине | Объёмный расход $Q$ | Массовый расход $\dot{m} = \rho_s Q_s$ |
| BHR | Расход в м³/с | Расход в условиях пользователя $(P_s, T_s)$ |
| $\varepsilon_I$ | $\approx -1/(\rho c_p) < 0$ (мал) | $\approx +0.3$ К/МПа (существен) |

---

## Задача I: гидродинамика

### Уравнение давления

$$\phi\,\frac{\partial\rho}{\partial t} - \frac{1}{r}\frac{\partial}{\partial r}\!\left(r\,\frac{\rho k}{\mu}\frac{\partial P}{\partial r}\right) = 0$$

Нелинейно: $\rho = \rho(P,T)$, $\mu = \mu(P,T)$. Решается методом Ньютона. Пористость $\phi$ — постоянная (сжимаемость скелета пренебрежима по сравнению со сжимаемостью газа).

### Матрица Якоби (для пласта $i$, трёхдиагональная)

$$J_{j,j}^{(i)} = \frac{\phi V_{ij}}{\tau}\frac{\partial\rho_{ij}}{\partial P_{ij}} + \frac{2\pi h_i}{\ln(r_{j+1}/r_j)}A_{j+1/2,i} + \frac{2\pi h_i}{\ln(r_j/r_{j-1})}A_{j-1/2,i}$$

$$J_{j,j\pm1}^{(i)} = -\frac{2\pi h_i}{\ln(r_{j\pm1}/r_j)}A_{j\pm1/2,i}, \quad A = \rho k/\mu$$

Производная плотности: $\partial\rho/\partial P = 1/(ZRT) - P(\partial Z/\partial P)/(Z^2RT)$.

### Давление в скважине

- **Ниже точки привязки** $z_\bh$: гидростатика $P_\mathrm{well}(z_i) = P_\bh + \bar\rho\,g(z_i-z_\bh)$; $\bar\rho$ вычислена при $(P_\bh, T_\bh)$
- **Выше точки привязки**: формула Адамова (раздел THP)

### Контроли

| Контроль | ГУ | Примечание |
|---|---|---|
| **RFP** | II рода: $\dot{m}_i = w_i Q_s \rho_s$ | $\rho_s$ — константа, Якоби не модифицируется |
| **BHP** | III рода (Дюпюи): $Q_{\mathrm{res},i} = \frac{2\pi h_i}{\ln(r_1/r_w)}\frac{\rho_{1,i}k_i}{\mu_{1,i}}(P_\mathrm{well}-P_{1,i})$ | $P_\mathrm{well}$ известно |
| **BHR** | III рода + доп. неизвестная $P_\bh$: $\sum Q_{s,i} = Q_s$ | $Q_{s,i} = Q_{\mathrm{res},i}\,\rho_{1,i}/\rho_s$ |
| **THP** | Формула Адамова: $P_\bh^2 = P_\wh^2 e^{2aL} + b Q_s^2$ | $a = \rho_m g/p_m$; $b = 8f\rho_s^2 p_m/(D^5\pi^2\rho_m)$ |

### Формула Адамова — параметры

Скважина вертикальная. Из `gas_launch.json`, узел `well`:
- `friction_factor` = $f$ ≈ 0.015
- `rho_m` = $\rho_m$ — плотность в характерной точке ствола
- `p_m` = $p_m$ — давление в той же точке
- `tube_diameter` = $D$

$L = z_\bh - z$ — расстояние от текущей точки до точки привязки.

### BHR: условия пользователя

$Q_s$ — расход при $(P_s, T_s)$, задаваемых пользователем раз и навсегда на всю историю расчёта (не стандартные атмосферные условия).

### WFP

$$\dot{m}_\mathrm{well}(z) = \sum_{z_i \geq z} \dot{m}_i + \sum_\mathrm{ЗКЦ}\dot{m}_\mathrm{cem}(z), \quad \dot{m}_i = w_i Q_s \rho_s$$

---

## Задача II: теплообмен

### Уравнение (итоговое)

$$C_p^\mathrm{eff}\,\frac{\partial T}{\partial t} + \rho c_p\,\mathbf{v}\cdot\nabla T = \operatorname{div}(\lambda\nabla T) + \rho c_p\varepsilon_I(\mathbf{v}\cdot\nabla P) + \phi(1 + \rho c_p\varepsilon_I)\frac{\partial P}{\partial t}$$

Где $1 + \rho c_p\varepsilon_I = \rho c_p\eta_S$. Единица в коэффициенте при $\partial P/\partial t$ обязательна — она соответствует адиабатическому нагреву даже идеального газа.

### Термодинамические коэффициенты для газа

$$\alpha_T = \frac{1}{T} - \frac{1}{Z}\left(\frac{\partial Z}{\partial T}\right)_P$$

$$\eta_S = \frac{\alpha_T T}{\rho c_p}, \quad \varepsilon_I = \frac{\alpha_T T - 1}{\rho c_p} = \eta_S - \frac{1}{\rho c_p}$$

**Важно о знаках:**
- При $T\alpha_T = 1$ (идеальный газ): $\varepsilon_I = 0$ (нет эффекта Джоуля–Томсона), но $S_{ad} = \phi\,\partial P/\partial t \neq 0$
- Для природного газа $\varepsilon_I \approx +0.3$ К/МПа (охлаждение при снижении давления)
- $\eta_S > 0$ всегда (нагрев при адиабатическом сжатии)

### Алгоритм шага $[t^n, t^{n+1}]$

1. Обновить $Z$, $\rho$, $\mu$, $c_p$, $\varepsilon_I$, $\eta_S$, $\alpha_T$ по $P^n$, $T^n$
2. Итерации Ньютона → $P^{n+1}$; затем обновить все свойства по $P^{n+1}$, $T^n$
3. Вычислить $\dot{m}_i$, $Q_{s,i}$, $P_\mathrm{well}(z_i)$, WFP
4. Решить тепловую СЛАУ с «замороженными» коэффициентами → $T^{n+1}$
5. Записать $P^{n+1}$, $T^{n+1}$, $Q_{s,i}$, $P_\mathrm{well}$, $T_\mathrm{well}$

---

## Файлы

- `reports/gp_formulation.tex` — основной документ (xelatex)
- `reports/gp_formulation.pdf` — PDF, 22 страницы
- `build/bin/GasProducer/gas_launch.json` — пример входных данных
