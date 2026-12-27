# 🧮 AppDimens Games — Mathematics & Calculus

> All kernels are validated by [`tools/oracle.py`](../tools/oracle.py) (30 cases, 0 failures) against the canonical family math, and by the [conformance kit](https://github.com/bodenberg/appdimens/tree/main/conformance) shared by every AppDimens library, which is generated from `appdimens-dynamic`.

## Symbols

| Symbol | Meaning | Value/Unit |
|---|---|---|
| $b$ | base value | dp |
| $d$ | selected screen dimension (after qualifier/inverter) | dp |
| $sw,\ w,\ h$ | smallest width · width · height | dp |
| $\rho$ | density | $dpi/160$ |
| $r_{AR}$ | normalized aspect ratio | $(max/min)/1.78$ |
| $L_{AR}$ | $\ln(r_{AR})$ | — |
| $K$ | AR sensitivity (default $0.08/30$) | — |

## Canonical constants

$$W_0 = 300\ \text{dp},\quad H_0 = 533\ \text{dp},\quad D_0 = 611.6305,\quad P_0 = 833$$

> **Audit note:** the family ships $D_0 = 611.6305$ while the true value is $\sqrt{300^2+533^2} = 611.6281550\ldots$. The literal is kept for **bit-parity** across Kotlin/C++/C#/Python (relative delta ≈ $3.8\times10^{-6}$).

## Engine formulas

| Strategy | Formula |
|---|---|
| SCALED | $f(b)=b\cdot\dfrac{d}{300}$; with AR: $b\left[1+(d-300)\left(\tfrac{0.10}{30}+K L_{AR}\right)\right]$ |
| PERCENT literal | $f(p)=\dfrac{p}{100}\cdot d$ |
| POWER | $f(b)=b\left(\dfrac{d}{300}\right)^{0.75}$ |
| FLUID | $b\left[0.8+0.4\,\mathrm{clamp}\!\left(\tfrac{d-320}{768-320},0,1\right)\right]$ |
| AUTO/BALANCED | $d\le480:\ b\cdot\frac{d}{300}$; else $b\left(\frac{480}{300}+0.4\ln(1+\frac{d-480}{300})\right)$ |
| LOGARITHMIC | $b(1+0.4\ln\frac{d}{300})$ if $d>300$, else $b(1-0.4\ln\frac{300}{d})$ |
| INTERPOLATED | $b+(b\frac{d}{300}-b)\cdot\tfrac12$ |
| DIAGONAL | $b\cdot\dfrac{\sqrt{min^2+max^2}}{611.6305}$ |
| PERIMETER | $b\cdot\dfrac{min+max}{833}$ |
| FIT / FILL | $b\cdot\min/\max\left(\dfrac{min}{300},\ \dfrac{max}{533}\right)$ |
| DENSITY | $b\cdot\rho$ |
| World FIT / FILL (`WorldScale.fitPx/fillPx`, native `scaleVecFit`) | $\min/\max\left(\dfrac{w}{W_d},\ \dfrac{h}{H_d}\right)\cdot\rho$ px per world unit — identical to `ViewportMode.FIT_ALL` / `CROP` |
| AR multiplier (`a` names, every strategy except SCALED and PERCENT, which use the additive form above) | $1 + K\ln\!\big((max/min)/1.78\big)$ |

## Custom strategies (`cdp`)

$$r = \frac{A(\text{window})}{A(\text{reference})},\quad f = \operatorname{clamp}\big(C(r)\cdot m\cdot \text{AR},\ f_{min},\ f_{max}\big),\quad \text{dp} = F\big(b,\ \operatorname{clampValue}(b\cdot f),\ f\big)$$

$C$ is a built-in curve (linear, power, logarithmic, interpolated, constant, breakpoints) or a **free-form expression** $E(r, \text{window})$ written as text; $F$ is an optional per-value formula. $f$ is memoized per `GameMetrics` snapshot, so factor-only strategies cost one multiply. Expressions run in 64-bit floating point and are rounded to `Float` at the end.

## Snapshot pre-computation matrix

Computed **once per window snapshot** (`GameMetrics.make`), consumed as single multiplies:

| Factor | Expression | Used by |
|---|---|---|
| `scale` | $sw/300$ | sdp fast lane |
| `wFactor/hFactor` | $w/300,\ h/300$ | wdp/hdp |
| `scaledArMul` | $1+(sw-300)(\tfrac{0.10}{30}+K L_{AR})$ | sdpa |
| `powerScale` | $(sw/300)^{0.75}$ | pwsdp |
| `autoScale` | AUTO piecewise | asdp/balanced |
| `logarithmicScale` | log piecewise | logsdp |
| `interpolatedScale` | $1+(\frac{sw}{300}-1)\cdot0.5$ | isdp |
| `diagonalScale` | $\sqrt{min^2+max^2}/D_0$ | dgsdp |
| `perimeterScale` | $(min+max)/P_0$ | prsdp |
| `fitScale/fillScale` | min/max ratios | ftsdp/flsdp |

```mermaid
journey
    title Lifecycle of a dimension call
    section Window change to frame
      Resize: 1: Surface/config change → GameScreen.update
      Snapshot: 3: Factors computed once (exact ln)
      Frame: 5: kernel = base × factor (≈2 ns)
```

## Resize fitting (AUTOSIZE)

Step table $[min, max]$ with spacing $step$ (ε-safe), then **binary search** for the largest candidate satisfying the fit predicate — $\mathcal{O}(\log n)$.

## Precision policy

IEEE-754 `float` on device; tests use family tolerance $\Delta \le 0.05$; oracle cross-checks in float64 with relative error $\le 10^{-6}$. Custom sensitivities are validated `isFinite` and never cached.
