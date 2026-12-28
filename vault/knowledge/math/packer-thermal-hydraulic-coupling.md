---
tags: [math, wellbore, BeggsBrill, thermodynamics, packer, Joule-Thomson, consistency]
date: 2026-12-24
---

# Тепловое и гидравлическое сопряжение на уровне пакера (Beggs–Brill, раздел 4.3)

Разбор условия сопряжения температуры на резком сужении ствола (эксплуатационная колонна $\to$ НКТ на глубине пакера $\ell_*$) в [BeggsBrill_statement.tex](../../../reports/BeggsBrill/BeggsBrill_statement.tex), подраздел 4.3.1 (`\label{sssec:thermal_packer_coupling}`).

---

## 1. Физическая постановка и система обозначений

Координата $\ell$ направлена вниз вдоль оси ствола ($\ell = 0$ на устье, $\ell = L$ на дне зумпфа). Пакер расположен на глубине $\ell_*$ строго выше верхнего перфорированного пласта. При добыче ($v_m < 0$) поток движется вверх из широкой эксплуатационной колонны (ЭК, индекс $c$, сторона $\ell_*^+$, площадь $A_c$, внутренний диаметр $D_c$) в узкую насосно-компрессорную трубу (НКТ, индекс $t$, сторона $\ell_*^-$, площадь $A_t$, внутренний диаметр $D_t$). Отношение диаметров:
$$\beta = \frac{D_t}{D_c} < 1, \qquad \frac{A_t}{A_c} = \beta^2.$$

На бесконечно коротком сужении без теплообмена со стенкой и бокового притока при фиксированной вертикальной координате $z(\ell_*)$ и постоянных расходах фаз $W_\alpha$ сохраняется поток полной энтальпии торможения (`eq:thermal_packer_jump_exact`):
$$\sum_{\alpha} W_\alpha\!\left(h_{\alpha,t} + \frac{v_{\alpha,t}^2}{2}\right) = \sum_{\alpha} W_\alpha\!\left(h_{\alpha,c} + \frac{v_{\alpha,c}^2}{2}\right).$$

---

## 2. Термодинамическое тождество и вывод скачка температуры

Из `eq:thermal_dh_identity` и `eq:thermal_alpha_jt_defs`:
$$dh_\alpha = c_{p,\alpha}\,dT + (1 - T\alpha_{T,\alpha})\frac{d\bar p}{\rho_\alpha} = c_{p,\alpha}\,dT - c_{p,\alpha}\varepsilon_{I,\alpha}\,d\bar p,$$
где коэффициент теплового расширения и коэффициент Джоуля – Томсона равны:
$$\alpha_{T,\alpha} = -\frac{1}{\rho_\alpha}\left(\frac{\partial\rho_\alpha}{\partial T}\right)_{\bar p}, \qquad \varepsilon_{I,\alpha} = \frac{T\alpha_{T,\alpha} - 1}{\rho_\alpha c_{p,\alpha}}.$$

Линеаризуя разность удельных энтальпий при малом перепаде давления и температуры на сужении (при общем давлении $\bar p$ для фаз и локально равновесной температуре $T_0$), получаем:
$$h_{\alpha,t} - h_{\alpha,c} \approx c_{p,\alpha}(T_{0,t} - T_{0,c}) - c_{p,\alpha}\varepsilon_{I,\alpha}(\bar p_t - \bar p_c).$$

Подстановка в баланс полной энтальпии торможения даёт:
$$\left(\sum_{\alpha} W_\alpha c_{p,\alpha}\right)(T_{0,t} - T_{0,c}) \approx \left(\sum_{\alpha} W_\alpha c_{p,\alpha}\varepsilon_{I,\alpha}\right)(\bar p_t - \bar p_c) - \frac{1}{2}\sum_{\alpha} W_\alpha (v_{\alpha,t}^2 - v_{\alpha,c}^2),$$
откуда следует `eq:thermal_packer_jump_T`:
$$T_{0,t} - T_{0,c} \approx \frac{\sum_{\alpha} W_\alpha c_{p,\alpha}\varepsilon_{I,\alpha}}{\sum_{\alpha} W_\alpha c_{p,\alpha}}(\bar p_t - \bar p_c) - \frac{\sum_{\alpha} W_\alpha (v_{\alpha,t}^2 - v_{\alpha,c}^2)}{2\sum_{\alpha} W_\alpha c_{p,\alpha}}.$$

В однофазном случае (одна фаза $\alpha$) формула сводится к балансу двух вкладов:
$$T_{0,t} - T_{0,c} \approx \underbrace{\varepsilon_{I,\alpha}(\bar p_t - \bar p_c)}_{\text{эффект Джоуля – Томсона}} \;-\; \underbrace{\frac{v_{\alpha,t}^2 - v_{\alpha,c}^2}{2c_{p,\alpha}}}_{\text{кинетический член}}.$$

---

## 3. Согласование знаков с гидравлическим скачком давления

Гидравлическое условие сопряжения `eq:bb_local_loss_jump` записано в универсальной по направлению течения форме:
$$\bar p(\ell_*^+) - \bar p(\ell_*^-) = \Delta\bar p_{\mathrm{rev}} - \zeta_{\mathrm{loc}}\,\Phi_{\mathrm{loc}}^2\,\frac{\rho_{\mathrm{ref}}}{2}\,v_{m,\mathrm{ref}}|v_{m,\mathrm{ref}}|,$$
где при почти постоянной плотности на коротком сужении обратимый перепад равен
$$\Delta\bar p_{\mathrm{rev}} = \frac{\rho_{\mathrm{ref}}}{2}\bigl[v_m^2(\ell_*^-) - v_m^2(\ell_*^+)\bigr].$$

В режиме добычи (восходящее течение от $c = \ell_*^+$ к $t = \ell_*^-$):
- скорость $v_{m,\mathrm{ref}} < 0$, поэтому $v_{m,\mathrm{ref}}|v_{m,\mathrm{ref}}| = -v_{m,\mathrm{ref}}^2 < 0$, и необратимый перепад давления положителен:
  $$\Delta\bar p_{\mathrm{irr}} = -\zeta_{\mathrm{loc}}\,\Phi_{\mathrm{loc}}^2\,\frac{\rho_{\mathrm{ref}}}{2}\,v_{m,\mathrm{ref}}|v_{m,\mathrm{ref}}| = +\zeta_{\mathrm{loc}}\,\Phi_{\mathrm{loc}}^2\,\frac{\rho_{\mathrm{ref}}}{2}\,v_{m,\mathrm{ref}}^2 > 0;$$
- из-за сужения $v_t > v_c$, поэтому обратимый перепад Бернулли также положителен:
  $$\Delta\bar p_{\mathrm{rev}} = \frac{\rho_{\mathrm{ref}}}{2}(v_t^2 - v_c^2) > 0;$$
- суммарный перепад давления вдоль потока положителен:
  $$\bar p_c - \bar p_t = \Delta\bar p_{\mathrm{rev}} + \Delta\bar p_{\mathrm{irr}} > 0 \iff \bar p_t - \bar p_c = -(\Delta\bar p_{\mathrm{rev}} + \Delta\bar p_{\mathrm{irr}}) < 0.$$

Таким образом, знаки в `eq:bb_local_loss_jump`, `eq:bb_local_loss_source` (где $\Delta\bar p_{\mathrm{irr}}$ введено с тем же знаком для добычи) и `eq:thermal_packer_jump_T` согласованы.

---

## 4. Предельные случаи

### 4.1. Несжимаемая жидкость (нефть, $\alpha_{T,o} = 0$)

При $\alpha_{T,o} = 0$ коэффициент Джоуля – Томсона принимает значение:
$$\varepsilon_{I,o} = -\frac{1}{\rho_o c_{p,o}}.$$

Подставим $\varepsilon_{I,o}$ и $\bar p_t - \bar p_c = -(\Delta\bar p_{\mathrm{rev}} + \Delta\bar p_{\mathrm{irr}})$ в однофазную форму `eq:thermal_packer_jump_T`:
$$\begin{aligned}
T_{0,t} - T_{0,c} &= \left(-\frac{1}{\rho_o c_{p,o}}\right)\bigl[-(\Delta\bar p_{\mathrm{rev}} + \Delta\bar p_{\mathrm{irr}})\bigr] - \frac{v_{o,t}^2 - v_{o,c}^2}{2c_{p,o}}\\
&= \frac{\Delta\bar p_{\mathrm{rev}}}{\rho_o c_{p,o}} + \frac{\Delta\bar p_{\mathrm{irr}}}{\rho_o c_{p,o}} - \frac{v_{o,t}^2 - v_{o,c}^2}{2c_{p,o}}.
\end{aligned}$$

Поскольку $\Delta\bar p_{\mathrm{rev}} = \frac{\rho_o}{2}(v_{o,t}^2 - v_{o,c}^2)$, выполняется тождество:
$$\frac{\Delta\bar p_{\mathrm{rev}}}{\rho_o c_{p,o}} = \frac{v_{o,t}^2 - v_{o,c}^2}{2c_{p,o}}.$$

Обратимое слагаемое в члене Джоуля – Томсона и кинетическое слагаемое взаимно сокращаются, оставляя только необратимый разогрев:
$$T_{0,t} - T_{0,c} = +\frac{\Delta\bar p_{\mathrm{irr}}}{\rho_o c_{p,o}} \ge 0.$$

**Физический смысл.** Для несжимаемой жидкости внутренняя энергия зависит только от температуры ($du_o = c_{p,o}\,dT$), а энтальпия равна $h_o = u_o + \bar p/\rho_o$. В отсутствие потерь ($\Delta\bar p_{\mathrm{irr}} = 0$) работа сил давления при разгоне в сужении целиком переходит в кинетическую энергию, и температура жидкости изменяться не может. Разогрев вызывает исключительно необратимая диссипация механической энергии $\Delta\bar p_{\mathrm{irr}}$.

### 4.2. Идеальный газ ($T\alpha_{T,g} = 1$)

Для идеального газа $T\alpha_{T,g} = 1$, следовательно $\varepsilon_{I,g} = 0$: член Джоуля – Томсона обращается в нуль, и изменение температуры определяется только ускорением потока:
$$T_{0,t} - T_{0,c} = -\frac{v_{g,t}^2 - v_{g,c}^2}{2c_{p,g}}.$$

При малой сжимаемости газа на коротком сужении ($\rho_{g,t} \approx \rho_{g,c}$, то есть при малом числе Маха и небольшом перепаде давления) из сохранения массового расхода $\rho_{g,c} v_{g,c} A_c = \rho_{g,t} v_{g,t} A_t$ следует:
$$v_{g,c} = \frac{A_t}{A_c}\,v_{g,t} = \left(\frac{D_t}{D_c}\right)^2 v_{g,t} = \beta^2 v_{g,t}, \qquad v_{g,c}^2 = \beta^4 v_{g,t}^2.$$

Подстановка в выражение для скачка температуры даёт:
$$T_{0,t} - T_{0,c} = -\frac{(1 - \beta^4)\,v_{g,t}^2}{2c_{p,g}} < 0.$$

**Физический смысл.** При разгоне в сужении кинетическая энергия газа черпается из его энтальпии, поэтому поток охлаждается. При заметном изменении плотности газа ($\rho_{g,t} < \rho_{g,c}$) соотношение $v_{g,c} = \beta^2 v_{g,t}$ перестаёт быть точным, и в уравнении следует использовать фактическое отношение скоростей $v_{g,c} = (\rho_{g,t}/\rho_{g,c})\beta^2 v_{g,t}$ (или точный баланс полной энтальпии).

---

## 5. Требование согласованности гидравлики и тепла

В упрощённой тепловой постановке (`eq:thermal_reduced_2B`) кинетический член $-(v_\alpha^2 - v_{\alpha,c}^2)/(2c_{p,\alpha})$ отбрасывается, а член Джоуля – Томсона сохраняется. Если при этом гидравлическая модель удерживает на пакере точечный обратимый перепад Бернулли $\Delta\bar p_{\mathrm{rev}}$, то подстановка $\bar p_t - \bar p_c = -(\Delta\bar p_{\mathrm{rev}} + \Delta\bar p_{\mathrm{irr}})$ в усечённое уравнение тепла для нефти даёт:
$$T_{0,t} - T_{0,c} = \frac{\Delta\bar p_{\mathrm{rev}}}{\rho_o c_{p,o}} + \frac{\Delta\bar p_{\mathrm{irr}}}{\rho_o c_{p,o}}.$$

Парного кинетического члена для компенсации $\Delta\bar p_{\mathrm{rev}}/(\rho_o c_{p,o})$ нет, поэтому модель порождает **ложный нагрев** даже для идеальной жидкости без трения (просто вследствие сужения канала и падения статического давления).

Отсюда следуют два допустимых согласованных варианта:
1. Сохранять в тепловом балансе оба парных члена: обратимый перепад $\Delta\bar p_{\mathrm{rev}}$ внутри члена Джоуля – Томсона и кинетический член $-(v_t^2 - v_c^2)/(2c_p)$.
2. При отбрасывании кинетического члена не включать $\Delta\bar p_{\mathrm{rev}}$ в член Джоуля – Томсона на сужении, передавая туда только необратимую потерю $\Delta\bar p_{\mathrm{irr}}$.

Для обычного перехода ЭК $\to$ НКТ ($\bar p_c = \bar p_t$ согласно подразделу 3.7.3) допустимо принимать $T_{0,t} = T_{0,c}$.

---

## 6. Численные оценки и граница применимости

По данным подраздела 4.4 `BeggsBrill_statement.tex` (строки 2746–2765) для перехода ЭК $\to$ НКТ ($\beta = 0.50$, $D_t = 0.062\text{ м}$, $D_c = 0.124\text{ м}$, $\Phi_{\mathrm{loc}}^2 = 1$):

| Среда | Параметры режима | $\Delta\bar p_{\mathrm{rev}}$ | $\Delta\bar p_{\mathrm{irr}}$ | Истинный вклад | Ложный вклад без кинетики |
|---|---|---|---|---|---|
| Нефть | $\rho_o = 850\text{ кг/м}^3$, $v_{m,t} = 5\text{ м/с}$ | $9.96\text{ кПа}$ | $3.98\text{ кПа}$ | $+0.002\text{ К}$ | $+0.006\text{ К}$ |
| Газ | $\rho_g = 50\text{ кг/м}^3$, $v_{m,t} = 25\text{ м/с}$ | $\Delta\bar p_{\mathrm{tot}} = 20.51\text{ кПа}$ | – | $-0.12\text{ К}$ (кинетика), $\sim\varepsilon_{I,g}\cdot0.021\text{ МПа}$ (JT) | – |

Для сильнодросселирующих узлов (штуцеров, клапанов, регуляторов притока с $\Delta\bar p_{\mathrm{irr}} \sim 1\text{–}10\text{ МПа}$) эти оценки неприменимы, и точный скачок полной энтальпии торможения `eq:thermal_packer_jump_exact` необходимо сохранять.

---

## 7. Идеи для верификации численной реализации

- **Аналитический тест 1 (идеальная несжимаемая жидкость):** $\alpha_{T,o} = 0$, $\zeta_{\mathrm{loc}} = 0$, $\Delta\bar p_{\mathrm{rev}} = \frac{\rho_o}{2}(v_{o,t}^2 - v_{o,c}^2) \ne 0 \implies$ расчётное изменение температуры $T_{0,t} - T_{0,c}$ должно быть равно нулю с машинной точностью (проверяет отсутствие ложного нагрева).
- **Аналитический тест 2 (вязкая несжимаемая жидкость):** $\alpha_{T,o} = 0$, $\zeta_{\mathrm{loc}} > 0 \implies T_{0,t} - T_{0,c} = \Delta\bar p_{\mathrm{irr}} / (\rho_o c_{p,o})$.
- **Аналитический тест 3 (идеальный газ, низкое число Маха):** $\varepsilon_{I,g} = 0$, $\rho_{g,t} \approx \rho_{g,c} \implies T_{0,t} - T_{0,c} = -(1 - \beta^4)v_{g,t}^2 / (2c_{p,g})$.

---

## See also

- [[beggs-brill-statement-notes]]
- [[heat-equation]]
- [[glossary]]
